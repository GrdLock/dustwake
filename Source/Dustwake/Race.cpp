#include "Race.h"
#include "UnrealClient.h"
#include "CanvasItem.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Engine/Font.h"
#include "Fonts/SlateFontInfo.h"
#include "Fonts/CompositeFont.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Compression.h"
#include "Misc/FileHelper.h"
#include "Misc/App.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "Sound/SoundWaveProcedural.h"

namespace Dust
{
// Keep the emissive nozzle, ribbon, wake and light spill in the same spectrum.
FLinearColor JetHue(int Pilot,FLinearColor C){
    if(Pilot==2||Pilot==5)return FLinearColor(C.B,.47f*C.G+.19f*C.B,.73f*C.R+.055f*C.B,C.A);
    if(Pilot==1||Pilot==3)return FLinearColor(C.R,.79f*C.B+.21f*C.G,.29f*C.B+.63f*C.G,C.A);
    return C;
}
constexpr double L=6000., Finish=18000.;
double Wrap(double S){return FMath::Fmod(S+L*10,L);}
double Tween(double X){X=FMath::Clamp(X,0.,1.);return X*X*(3.-2.*X);}
#include "Season.inl"
double Edge(double S){
    if(Route){
        double U=Wrap(S);
        return Tour[Route].Width+Tween((360.-FMath::Min(U,L-U))/220.)*14.+2.5*sin(U*UE_DOUBLE_PI*7./L)-3.2*Tween((U-580.)/300.)*Tween((5790.-U)/290.)*FMath::Square(sin(U*.006))+25.*ForkRatio(U);
    }
    S=Wrap(S);
    double Canyon=FMath::Max3(Tween((S-950)/430)*Tween((2430-S)/410),Tween((S-3030)/540)*Tween((4600-S)/440),.55*Tween((S-4960)/220)*Tween((5660-S)/260));
    return 37.8-21*Canyon+3*sin(S*.009);
}
double Ease(double From,double To,double Dt,double Rate){return From+(To-From)*(1.-exp(-Dt*Rate));}
FString Clock(double T){
    int32 Cs=int32(T*100.);
    return FString::Printf(TEXT("%02d:%02d.%02d"),Cs/6000,(Cs/100)%60,Cs%100);
}
template<class T> T* Part(AActor* A){
    T* C=NewObject<T>(A);
    C->SetMobility(EComponentMobility::Movable);
    C->SetupAttachment(A->GetRootComponent());
    C->RegisterComponent();
    return C;
}
}
using namespace Dust;
#include "TrackAudio.inl"
ADustGameMode::ADustGameMode(){
    DefaultPawnClass=nullptr;HUDClass=ADustHUD::StaticClass();
}
FVector ADustHUD::At(double S,double X,double Z) const{
    double D=Wrap(S),A=Angle(D);int I=FMath::Clamp(int(D),0,5999);
    return 100.*(FMath::Lerp(Path[I],Path[I+1],D-I)+FVector(-sin(A)*X,cos(A)*X,Z));
}
FRotator ADustHUD::Facing(double S,double X) const{return (At(S+1,X)-At(S-1,X)).Rotation();}
void ADustHUD::Sky(){
    auto* Sun=Part<UDirectionalLightComponent>(Stage);
    KeyLight=Sun;Fog=nullptr;Sun->SetWorldRotation(FRotator(-25,57,0));Sun->SetIntensity(11.1f);
    Sun->SetLightSourceAngle(1.17f);Sun->SetIndirectLightingIntensity(1.21f);
    Sun->SetVolumetricScatteringIntensity(1.54f);
    Sun->SetLightColor(FLinearColor(1,.855f,.682f));Sun->SetAtmosphereSunLight(true);
    Sun->SetCastShadows(true);Sun->SetDynamicShadowDistanceMovableLight(48000);
    Part<USkyAtmosphereComponent>(Stage);
    auto* Clouds=Part<UVolumetricCloudComponent>(Stage);
    if(auto* CloudMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst")))
        Clouds->SetMaterial(CloudMat);
    auto* SkyLight=Part<USkyLightComponent>(Stage);
    SkyLight->SetIntensity(1.48f);SkyLight->SetRealTimeCaptureEnabled(true);
    auto* Haze=Part<UExponentialHeightFogComponent>(Stage);
    Fog=Haze;Haze->SetFogDensity(.037f);Haze->SetFogHeightFalloff(.18f);Haze->SetStartDistance(4600);
    Haze->SetFogInscatteringColor(FLinearColor(.56f,.64f,.74f));Haze->SetVolumetricFog(true);
    Haze->SetVolumetricFogScatteringDistribution(.59f);
    for(auto& Marker:MarkerLights){
        Marker=Part<UPointLightComponent>(Stage);Marker->SetCastShadows(false);
        Marker->SetLightColor(FLinearColor(.067f,.57f,1.f));Marker->SetAttenuationRadius(530);
        Marker->SetIntensityUnits(ELightUnits::Candelas);Marker->SetSourceRadius(29);
        Marker->SetIntensity(14);Marker->SetVolumetricScatteringIntensity(.4f);
    }
    for(auto& Light:Fire){
        Light=Part<UPointLightComponent>(Stage);Light->SetLightColor(FLinearColor(.06f,.69f,1.f));
        Light->SetCastShadows(false);Light->SetSourceRadius(38);Light->SetAttenuationRadius(645);Light->SetIntensityUnits(ELightUnits::Candelas);Light->SetIntensity(7);
    }
    for(auto& Lamp:Lamps){
        Lamp=Part<UPointLightComponent>(Stage);
        Lamp->SetCastShadows(false);Lamp->SetIntensityUnits(ELightUnits::Candelas);
        Lamp->SetLightColor(FLinearColor(1.f,.438f,.137f));Lamp->SetAttenuationRadius(2150);
        Lamp->SetSourceRadius(51.f);Lamp->SetIntensity(620);
        Lamp->SetVolumetricScatteringIntensity(.42f);
    }
    Camera=GetWorld()->SpawnActor<ACameraActor>();
    UCameraComponent* CC=Camera->GetCameraComponent();CC->bConstrainAspectRatio=false;
    FPostProcessSettings& PP=CC->PostProcessSettings;
    PP.bOverride_AutoExposureMethod=true;PP.AutoExposureMethod=AEM_Manual;
    PP.bOverride_AutoExposureApplyPhysicalCameraExposure=true;PP.AutoExposureApplyPhysicalCameraExposure=false;
    PP.bOverride_AutoExposureBias=true;PP.AutoExposureBias=-.68f;
    PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.93f;
    PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.225f;
    PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=.117f;
    PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=3.4f;
    PP.bOverride_ColorContrast=true;PP.ColorContrast=FVector4(1.04,1.035,1.015,1);
    PP.bOverride_AmbientOcclusionIntensity=true;PP.AmbientOcclusionIntensity=.86f;
    PP.bOverride_LensFlareIntensity=true;PP.LensFlareIntensity=.12f;
    PP.bOverride_ColorSaturation=true;PP.ColorSaturation=FVector4(.98,1.,1.,.86);
    PP.bOverride_ColorGain=true;PP.ColorGain=FVector4(1.016,1.022,1.055,1.);
    PP.bOverride_ColorGainShadows=true;PP.ColorGainShadows=FVector4(.89,1.025,1.14,1.);
    PP.bOverride_ColorSaturationShadows=true;PP.ColorSaturationShadows=FVector4(.97,1.,1.,.93);
    PlayerOwner->bAutoManageActiveCameraTarget=false;PlayerOwner->SetViewTarget(Camera);
}
void ADustHUD::LoadCircuit(){
    TArray<uint8> Buf,Raw;
    if(!FFileHelper::LoadFileToArray(Buf,*(FPaths::ProjectContentDir()/TEXT("Circuit/Caldera.bin")))||Buf.Num()<8)return;
    int32 Size=0;FMemory::Memcpy(&Size,Buf.GetData(),4);
    if(Size<=0||Size>540000000)return;
    Raw.SetNumUninitialized(Size);
    if(!FCompression::UncompressMemory(NAME_Zlib,Raw.GetData(),Size,Buf.GetData()+4,Buf.Num()-4))return;
    Buf.Empty();
    FMemoryReader R(Raw);
    auto Num=[&](){int32 I=0;R<<I;return I;};
    auto Vec=[&](){float A=0,B=0,C=0;R<<A<<B<<C;return FVector(A,B,C);};
    const int Format=Num();if(Format!=32467&&Format!=32468)return;
    for(int I=0;I<=6000;I++)Path.Add(Vec());
    for(auto* Arr:{&Gates,&Pillars}){
        int K=Num();if(K<0||K>100)return;
        for(int I=0;I<K;I++)Arr->Add(Vec());
    }
#if WITH_EDITOR
    // The editor game host uses the prebuilt textures as a fallback. Replace their
    // source data for this process only and let UE cache the native BC5/BC1 mips.
    if(IsRunningGame()){
        TArray<uint8> Data,Input;
        for(const TCHAR* Key:{TEXT("Dune"),TEXT("DuneN"),TEXT("Mesa"),TEXT("MesaN"),TEXT("Enamel"),TEXT("EnamelN"),TEXT("Alloy"),TEXT("AlloyN"),TEXT("Plume")}){
            const FString Name(Key);
            int32 Resolution=(Name.StartsWith(TEXT("Dune"))||Name.StartsWith(TEXT("Mesa")))?4096:2048;
            int32 Bytes=Resolution*Resolution*4;Data.SetNumUninitialized(Bytes);
            if(!FFileHelper::LoadFileToArray(Input,*(FPaths::ProjectContentDir()/TEXT("Circuit")/(Name+TEXT(".dwmap")))))continue;
            if(!FCompression::UncompressMemory(NAME_Zlib,Data.GetData(),Bytes,Input.GetData(),Input.Num()))continue;
            UTexture2D* Tile=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Surfaces/T_%s.T_%s"),Key,Key));
            if(Tile){
                Tile->Source.Init(Resolution,Resolution,1,1,TSF_BGRA8,Data.GetData());
                Tile->PostEditChange();
                UE_LOG(LogTemp,Display,TEXT("Loaded %d surface %s"),Resolution,Key);
            }
        }
    }
#endif
    UMaterialInterface* M[9]={};
    for(int I=0;I<9;I++){
        M[I]=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Surfaces/M_DW%d.M_DW%d"),I,I));
        if(!M[I])M[I]=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineDebugMaterials/VertexColorMaterial.VertexColorMaterial"));
    }
    for(int I=0;I<9;I++)Surfaces[I]=M[I];
    UMaterialInterface* Exhaust=M[8];
#if !WITH_EDITOR
    if(auto* Nozzle=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Surfaces/M_DW9.M_DW9")))Exhaust=Nozzle;
#endif
#if WITH_EDITOR
    if(UMaterial* DustShader=Cast<UMaterial>(M[8])){
        for(auto& Obj:DustShader->GetExpressions()){
            if(UMaterialExpressionTextureSample* Map=Cast<UMaterialExpressionTextureSample>(Obj.Get())){
                if(Map->SamplerType==SAMPLERTYPE_Grayscale){
                    Map->SamplerType=SAMPLERTYPE_Color;
                    DustShader->PostEditChange();
                    UE_LOG(LogTemp,Display,TEXT("Adjusted legacy dust sampler for color texture."));
                }
            }
        }
        // The ion sheath has its own additive blend. It uses the same soft
        // opacity field as the sand, but a much higher emissive output.
        UMaterial* JetMat=DuplicateObject<UMaterial>(DustShader,GetTransientPackage());
        JetMat->BlendMode=BLEND_Additive;
        for(auto& Expression:JetMat->GetExpressions()){
            if(auto* Gain=Cast<UMaterialExpressionConstant>(Expression.Get()))Gain->R=11.f;
        }
        JetMat->PostEditChange();Exhaust=JetMat;
    }
#endif
    auto NewMesh=[&](){
        auto* C=Part<UProceduralMeshComponent>(Stage);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);
        C->SetGenerateOverlapEvents(false);return C;
    };
    int Count=Num();if(Count!=57)return;
    for(int G=0;G<Count;G++){
        auto* C=G<56?NewMesh():nullptr;
        if(G<50)HomeMesh.Add(C);
        if(G>=50&&G<56)Runs[G-50].Body=C;
        int Sections=Num();if(Sections>9)return;
        for(int J=0;J<Sections;J++){
            int Kind=Num(),N=Num();const bool Shared=Format==32468&&(Kind==1||Kind==2);
            int Elements=Shared?Num():N;
            if(Kind<0||Kind>=9||N<0||N>1500000||Elements<0||Elements>2400000||Elements%3!=0)return;
            if(R.TotalSize()-R.Tell()<44LL*N+(Shared?4LL*Elements:0LL))return;
            TArray<FVector> P,Normals;TArray<int32> Tris;TArray<FVector2D> UV;
            TArray<FLinearColor> Colors;TArray<FProcMeshTangent> Tangents;
            P.Reserve(N);Normals.Reserve(N);Tris.Reserve(Elements);UV.Reserve(N);Colors.Reserve(N);Tangents.Reserve(N);
            for(int I=0;I<N;I++){
                FVector V=Vec(),Normal=Vec();float U=0,T=0;R<<U<<T;
                FVector Col=Vec();
                if(G==56){
                    double TailFraction=FMath::Clamp(-V.X/3.19,0.,1.);
                    Col=FVector(.52*exp(-3.82*TailFraction),.085+.86*exp(-3.1*TailFraction),1.-.39*TailFraction);
                }
                P.Add(V*100.);Normals.Add(Normal);UV.Add(FVector2D(U,T));if(!Shared)Tris.Add(I);
                auto Linear=[](double A){return float(pow(FMath::Clamp(A,0.,1.),2.05));};
                Colors.Add(FLinearColor(Linear(Col.X),Linear(Col.Y),Linear(Col.Z),1.f));
                if(!Shared&&I%3==2){
                    FVector Side=P[I-1]-P[I-2],Up=P[I]-P[I-2];
                    FVector2D A=UV[I-1]-UV[I-2],B=UV[I]-UV[I-2];
                    double Det=A.X*B.Y-B.X*A.Y;
                    FVector Axis=FMath::Abs(Det)>1e-9?((Side*B.Y-Up*A.Y)/Det).GetSafeNormal():Side.GetSafeNormal();
                    for(int K=0;K<3;K++)Tangents.Emplace(Axis,Det>0);
                }
            }
            if(Shared){
                // Share the smooth terrain vertices. Accumulate tangent directions
                // per UV island so specular light flows across the rock strata.
                TArray<FVector> Sum;Sum.SetNumZeroed(N);
                TArray<int32> Flip;Flip.SetNumZeroed(N);
                for(int T=0;T<Elements;T+=3){
                    int A=Num(),B=Num(),D=Num();
                    if(!P.IsValidIndex(A)||!P.IsValidIndex(B)||!P.IsValidIndex(D))return;
                    FVector Side=P[B]-P[A],Up=P[D]-P[A];
                    FVector2D U=UV[B]-UV[A],V=UV[D]-UV[A];
                    double Det=U.X*V.Y-V.X*U.Y;
                    FVector Axis=FMath::Abs(Det)>1.e-10?((Side*V.Y-Up*U.Y)/Det).GetSafeNormal():Side.GetSafeNormal();
                    for(int K:{A,B,D}){Tris.Add(K);Sum[K]+=Axis;Flip[K]+=Det>0?1:-1;}
                }
                for(int I=0;I<N;I++){
                    FVector Tangent=FVector::VectorPlaneProject(Sum[I],Normals[I]).GetSafeNormal();
                    if(Kind==1&&Normals[I].Z>.1){
                        // Use dV at the vertex, independent of section boundaries.
                        // Bake.cjs uses X across the grid and Z down its length.
                        const double X=P[I].Y*.01,Z=P[I].X*.01;
                        const double A=3.21*cos(.045*Z-.031*X);
                        const double B=1.21*cos(.074*X+.033*Z);
                        const double D=.236*cos(.153*X-.19*Z);
                        const double Vx=.51-.031*A+.074*B+.153*D;
                        const double Vz=.867+.045*A+.033*B-.19*D;
                        Tangent=FVector(-Vx,Vz,(Normals[I].X*Vx-Normals[I].Y*Vz)/Normals[I].Z).GetSafeNormal();
                        Flip[I]=1;
                    }
                    if(Tangent.IsNearlyZero())Tangent=FVector::CrossProduct(Normals[I],FMath::Abs(Normals[I].Z)>.93?FVector::RightVector:FVector::UpVector).GetSafeNormal();
                    Tangents.Emplace(Tangent,Flip[I]>0);
                }
            }
            auto AddSection=[&](UProceduralMeshComponent* PartMesh){
                PartMesh->CreateMeshSection_LinearColor(J,P,Tris,Normals,UV,Colors,Tangents,false,false);
                PartMesh->SetMaterial(J,M[Kind]);
            };
            if(C){
                AddSection(C);
                if(G>=50&&Kind==4){
                    PanelIndex[G-50]=J;
                    for(auto& V:C->GetProcMeshSection(J)->ProcVertexBuffer)BodyColors[G-50].Add(V.Color);
                }
            }
            else {
                // A small hot core, crossed translucent ribbons and downstream
                // compression diamonds. The camera sees a soft profile on bank.
                TArray<FVector> Verts;
                TArray<FVector2D> Coords;
                TArray<FLinearColor> Glow;
                TArray<int32> Ids;
                auto Strip=[&](double Start,double End,double Radius,double Spin,FLinearColor Tint,int Steps){
                    int Base=Verts.Num();
                    for(int Q=0;Q<=Steps;Q++){
                        double F=double(Q)/Steps;
                        double Rad=Radius*(1.-.59*F)*(1.+.081*sin(24.*F+Spin));
                        FVector Centre(-FMath::Lerp(Start,End,F),F*F*3.*sin(Spin*6.),F*F*5.);
                        FVector Span(0,Rad*cos(Spin),Rad*sin(Spin));
                        for(int Dir:{-1,1}){
                            Verts.Add(Centre+Span*Dir);Coords.Emplace(F*.51+.487,Dir<0?0.:1.);
                            Glow.Add(FLinearColor::LerpUsingHSV(Tint,FLinearColor(.018f,.068f,.53f),float(F*.96)));
                        }
                        if(Q){
                            int K=Base+Q*2;
                            Ids.Append({K-2,K-1,K,K,K-1,K+1});
                        }
                    }
                };
                for(int Index=0;Index<3;Index++){
                    double A=Index*UE_DOUBLE_PI/3.;
                    Strip(0,333,92,A,FLinearColor(.044f,.38f,1.f),18);
                    Strip(0,213,50,A+.19,FLinearColor(.62f,.98f,1.f),13);
                    for(int Shock=0;Shock<4;Shock++)
                        Strip(24.+47*Shock,71.+47*Shock,30.-Shock*3.5,A,FLinearColor(.21f,.67f,1.f),4);
                }
                for(auto& Car:Runs)for(auto& Flame:Car.Flame){
                    auto* Jet=NewMesh();Jet->SetCastShadow(false);
                    TArray<FLinearColor> Plume=Glow;
                    for(auto& Color:Plume)Color=Dust::JetHue(int(&Car-Runs),Color);
                    Jet->CreateMeshSection_LinearColor(0,Verts,Ids,{},Coords,Plume,{},false,false);
                    Jet->CreateDynamicMaterialInstance(0,Exhaust);Flame=Jet;
                }
            }
        }
    }
    if(R.IsError()||R.Tell()!=Raw.Num())return;
    if(M[8]&&M[8]->GetBlendMode()==BLEND_Translucent){
        for(int I=0;I<272;I++){
            auto* Puff=NewMesh();Puff->SetCastShadow(false);
            TArray<FVector> Q={{0,-100,-100},{0,-100,100},{0,100,100},{0,100,-100}};
            TArray<int32> Idx={0,1,2,2,3,0};
            TArray<FVector2D> UV={{0,1},{0,0},{1,0},{1,1}};
            TArray<FLinearColor> Col;Col.Init(I<12?Dust::JetHue(I/2,FLinearColor(.048f,.47f,1.f)):I%3==0?FLinearColor(.62f,.42f,.245f):FLinearColor(.842f,.607f,.374f),4);
            Puff->CreateMeshSection_LinearColor(0,Q,Idx,{},UV,Col,{},false,false);
            Puff->CreateDynamicMaterialInstance(0,I<12?Exhaust:M[8]);Puff->SetVisibility(false);
            if(I<12){Corona.Add(Puff);continue;}
            if(I<32){Drift.Add(Puff);continue;}
            DustWidth.Add(1);DustSpin.Add(0);
            Dust.Add(Puff);DustLife.Add(0.);DustVelocity.Add(FVector::ZeroVector);
        }
    }
    HomePath=Path;HomeGates=Gates;HomePillars=Pillars;
    Ready=true;UE_LOG(LogTemp,Display,TEXT("Dustwake circuit ready. Loaded 57 geometry batches."));
}

#include "Routes.inl"
#include "Display.inl"
#include "Career.inl"

void ADustHUD::BeginPlay(){
    Super::BeginPlay();
    Route=0;
    Stage=GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Stage);Stage->SetRootComponent(Root);Root->RegisterComponent();
    LoadCircuit();if(!Ready)return;
    Sky();Mix=MakeShared<FTrackAudio>();Mix->Init(Stage,Motor);
    Test=FParse::Param(FCommandLine::Get(),TEXT("DustwakeTest"));
    Demo=FParse::Param(FCommandLine::Get(),TEXT("DustwakeDemo"));
    MeasureLaps=Demo&&(FParse::Param(FCommandLine::Get(),TEXT("DustwakeBenchmark"))||
        IFileManager::Get().FileExists(*(FPaths::ProjectSavedDir()/TEXT("Benchmark.flag"))));
    int Previews=0;
    for(int I=0;I<10;I++){
        FString File=FPaths::ProjectContentDir()/TEXT("Circuit")/FString::Printf(TEXT("Tour%02d.dwpreview"),I);
        TArray<uint8> PNG;
        if(FFileHelper::LoadFileToArray(PNG,*File)){
            Postcards[I].Reset(FImageUtils::ImportBufferAsTexture2D(PNG));
            if(Postcards[I].IsValid())Previews++;
        }
    }
    UE_LOG(LogTemp,Display,TEXT("Course previews loaded %d"),Previews);
    ReadVideo();ReadProfile();ApplyCraft();Difficulty=Save.Level;Best=Save.Times[0];
    ResetRace();SetPhase(Test?1:0);MoveScene(.016);
}
void ADustHUD::SetPhase(int Phase){
    State=Phase;bool bMenu=State==0||State>2;
    PlayerOwner->SetShowMouseCursor(bMenu);
    if(bMenu)PlayerOwner->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
    else PlayerOwner->SetInputMode(FInputModeGameOnly());
}
void ADustHUD::ResetRace(){
    SampleDone=false;ProbeLast=0.;FrameDurations.Reset();
    Timer=0;Remaining=3.25;Place=6;Lap=1;Energy=1;Lock=Pad=Shake=SmoothX=Roll=SmoothedJet=0;LastPad=-100;
    for(double& T:Splits)T=0;
    const double Grid[]={0,14,17,33,36,39},Offsets[]={0,-9,10,-15,2,15};
    for(int I=0;I<6;I++){
        auto& R=Runs[I];R.Previous=-100;R.Charge=1;R.PadTime=0;R.Burning=false;R.S=Grid[I];R.X=Offsets[I];
        R.VX=R.V=R.Bank=R.Yaw=R.VZ=R.Lift=R.Hit=R.Jet=R.End=0;
        CastChecked<USceneComponent>(R.Body)->SetVisibility(true);
        for(auto* C:R.Flame)CastChecked<USceneComponent>(C)->SetVisibility(true);
    }
    for(int I=0;I<Dust.Num();I++){DustLife[I]=0;Dust[I]->SetVisibility(false);}
    SetPhase(1);
}
void ADustHUD::Tick(float DeltaTime){
    Super::Tick(DeltaTime);if(!Ready||!PlayerOwner)return;
    if(QueuedTrack>=0){
        IntroFrame++;
        if(Demo&&IntroFrame==2&&Series){
            FString ShotName=FString::Printf(TEXT("Screenshots/Series%dBrief.png"),QueuedTrack);
            FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/ShotName),false,false);
        }
        bool Skip=PlayerOwner->WasInputKeyJustPressed(EKeys::Enter)||PlayerOwner->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);
        if(IntroFrame>=3&&(Demo||Skip||FPlatformTime::Seconds()-IntroStart>=.86))BeginEvent();
    }else if(Demo)CheckRun();else Navigate();
    if(!Demo&&!Test&&(State==1||State==2)&&!FApp::HasFocus()){
        LastState=State;SetPhase(3);Panel(Pause);
    }
    double Dt=FMath::Min(double(DeltaTime),.20);
    if(State<3&&QueuedTrack<0){
        Elapsed+=Dt;
        if(State==1){Remaining-=Demo?.82:Dt;if(Remaining<=0)SetPhase(2);}
        if(State==2){
            bool GridTest=Demo&&Series&&!Route&&Timer<5.;
            if(GridTest){
                if(!ProbeFrames)ProbeStart=FPlatformTime::Seconds();
                ProbeFrames++;
                if(Timer+Dt>=5.)UE_LOG(LogTemp,Display,TEXT("QA live sample %d frames in %.3f wall seconds"),ProbeFrames,FPlatformTime::Seconds()-ProbeStart);
            }
            // Measure the second lap approaching and traversing the first tunnel.
            // The first lap is for screenshots. Hold off on further readbacks during the sample.
            double Offset=Runs[0].S-L-Tour[Route].Bore[0][0];
            bool Sample=MeasureLaps&&Series&&!SampleDone&&Lap==2&&Offset>=-435.;
            if(Sample){
                double Now=FPlatformTime::Seconds();
                if(ProbeLast>0.)FrameDurations.Add((Now-ProbeLast)*1000.);
                ProbeLast=Now;
                if(Offset>400.&&FrameDurations.Num()){
                    FrameDurations.Sort();
                    double Total=0.;int Hitches=0,N=FrameDurations.Num();
                    for(double Ms:FrameDurations){Total+=Ms;Hitches+=Ms>50.;}
                    UE_LOG(LogTemp,Display,TEXT("QA benchmark %d frames %d FPS %.2f P95 %.2f P99 %.2f over50 %d"),
                        Route,N,1000.*N/Total,FrameDurations[(N-1)*95/100],FrameDurations[(N-1)*99/100],Hitches);
                    SampleDone=true;
                }
            }
            double Debt=GridTest||Sample?Dt:Demo?(EndClock>0||FScreenshotRequest::IsScreenshotRequested()?1./60.:Lap>1?2.:1.):Test?1.:Dt;
            while(Debt>1e-8&&State==2){double Sub=FMath::Min(Debt,1./120.);Step(Sub);Debt-=Sub;}
        }
        MoveScene(Dt);
    }
    Mix->Master=Save.Volume[0]*.1f;Mix->ScoreGain=Save.Volume[1]*.1f;Mix->Effects=Save.Volume[2]*.1f;
    Mix->Render(Motor,Runs,State,Remaining,Lap,Pad,Shake,Silent,PlayerOwner->IsInputKeyDown(KeyFor(Save.Keys[1]))||PlayerOwner->IsInputKeyDown(EKeys::Down)||PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.12,
        Demo||Test||PlayerOwner->IsInputKeyDown(KeyFor(Save.Keys[0]))||PlayerOwner->IsInputKeyDown(EKeys::Up)||PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.12);
}
void ADustHUD::Step(double Dt){
    Timer+=Dt;auto& P=Runs[0];
    Shake=FMath::Max(0.,Shake-Dt);Lock=FMath::Max(0.,Lock-Dt);Pad=FMath::Max(0.,Pad-Dt);
    // Keep a tap that began and ended between rendered frames for this frame's physics steps.
    auto Down=[this](FKey K){return PlayerOwner->IsInputKeyDown(K)||PlayerOwner->WasInputKeyJustPressed(K);};
    bool Throttle=Down(KeyFor(Save.Keys[0]))||Down(EKeys::Up)||PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis)>.12||Test||Demo;
    bool Brake=Down(KeyFor(Save.Keys[1]))||Down(EKeys::Down)||PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis)>.12;
    double Stick=PlayerOwner->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    if(FMath::Abs(Stick)<.14)Stick=0;
    double Input=FMath::Clamp(Stick+int(Down(KeyFor(Save.Keys[3]))||Down(EKeys::Right))-int(Down(KeyFor(Save.Keys[2]))||Down(EKeys::Left)),-1.,1.);
    if(Test||Demo){
        double TargetX=0;
        for(auto A:Pillars)if(A.X-Wrap(P.S)<136&&A.X-Wrap(P.S)>-15&&FMath::Abs(A.Y)<A.Z+6)TargetX=A.Y+(A.Y>0?-1.:1.)*(A.Z+8.);
        if(ForkRatio(P.S+100)>.02||Island(P.S)>0)TargetX=(Lap==2?1.:-1.)*(FMath::Max(Island(P.S),Island(P.S+95))+7);
        Input=FMath::Clamp(.18*(TargetX-P.X)-.023*P.VX,-1.,1.);
        if(Demo)Brake=Timer>13.1&&Timer<13.34;
    }
    bool Boost=((Demo&&FMath::Fmod(Timer,7.)<2.)||Down(KeyFor(Save.Keys[4]))||Down(EKeys::LeftShift)||Down(EKeys::Gamepad_FaceButton_Bottom))&&Energy>0&&Lock<=0&&!Brake;
    Energy=FMath::Clamp(Energy+Dt*(Boost?-.327:Brake?.155:.084+Save.Mods[Installed][2]*.006),0.,1.);
    if(Energy<=0)Lock=1.8;
    bool Jet=Boost||Pad>0;
    P.Jet=Ease(P.Jet,Jet?1.:0.,Dt,9);
    double Goal=Brake?(Throttle?49.:0.):Jet?160.+JetBonus[Installed]+Save.Mods[Installed][2]*2.:Throttle?122.+PaceBonus[Installed]+Save.Mods[Installed][0]*2.:0.;
    double Rate=Brake?80.:Goal>P.V?(Jet?49.:36.+Save.Mods[Installed][0]*1.4-P.V*.178):Throttle?30.:15.;
    P.V+=FMath::Clamp(Goal-P.V,-Rate*Dt,Rate*Dt);
    double Curve=(Angle(P.S+39)-Angle(P.S-6))/45.;
    double Pull=FMath::Clamp(Curve*P.V*P.V*.34,-25.,25.);
    P.VX=Ease(P.VX,Input*FMath::Min(1.,P.V*.052)*((Brake?46.:39.)+TurnBonus[Installed]+Save.Mods[Installed][1]*2.)-Pull,Dt,Brake?7.6:5.3);
    P.Bank=Ease(P.Bank,FMath::Clamp(Input*.46+Curve*P.V*.39,-.78,.78),Dt,5.3);
    P.Yaw=Ease(P.Yaw,Input*.175+P.VX*.003,Dt,5);
    for(int I=0;I<6;I++){
        FPilotRun& R=Runs[I];if(R.End>0)continue;
        double U=Wrap(R.S);R.Hit=FMath::Max(0.,R.Hit-Dt);
        if(I>0){
            // Pick an apex, a boost strip or a clear passing lane, then steer toward it.
            double LineBias[]={0,-.9,1.,-.5,.72,-.2};
            double Pace[]={0,1.,.986,.992,.965,.976};
            double Bend=Angle(R.S+98)-Angle(R.S+6);
            double Next=Angle(R.S+210)-Angle(R.S+110);
            double Intent=LineBias[I],Skill=Pace[I];
            double X=FMath::Clamp(30*Bend-15*Next,-9.,9.)+Intent*3+sin(R.S*.008+I*1.82)*1.7;
            bool Trail=false;
            R.PadTime=FMath::Max(0.,R.PadTime-Dt);
            for(auto A:Gates){
                double Ahead=A.X-U;
                if(Ahead<10&&Ahead>-11&&FMath::Abs(A.Y-R.X)<6&&R.S-R.Previous>27){
                    R.Previous=R.S;R.PadTime=1.25;R.Charge=FMath::Min(1.,R.Charge+.23);
                }
                if(Ahead>0&&Ahead<205&&((int(A.X)+I*3+int(R.S/L))%8>=((I==1?1:3)+(Difficulty==0?2:0))))
                    X=FMath::Lerp(X,A.Y+Intent*2.6,Tween((205.-Ahead)/112.));
            }
            for(auto& B:Runs)if(&B!=&R&&!B.End){
                double Gap=B.S-R.S;
                if(Gap>6&&Gap<48&&FMath::Abs(B.X-R.X)<5.7)Trail=true;
                if(Gap>0&&Gap<42&&FMath::Abs(B.X-X)<8.6){
                    double Side=FMath::Abs(B.X-R.X)<.4?Intent:R.X-B.X;
                    if(FMath::Abs(B.X)>Edge(R.S)-9)Side=-B.X;
                    X=FMath::Lerp(X,B.X+(Side>0?9.5:-9.5),Tween((42-Gap)/26));
                }
            }
            for(auto A:Pillars){
                double Gap=A.X-U;
                if(Gap<-18||Gap>185)continue;
                double Side=FMath::Abs(A.Y)<4?Intent:-A.Y;
                double Marg=A.Z+5.8;
                double Safe=Side>0?FMath::Max(X,A.Y+Marg):FMath::Min(X,A.Y-Marg);
                X=FMath::Lerp(X,Safe,Tween((185-Gap)/99)*Tween((Gap+18)/12));
            }
            if(ForkRatio(R.S+100)>.02||Island(R.S)>0){
                double Lane=FMath::Max(Island(R.S),Island(R.S+95))+8.5;
                X=(I%2?-1.:1.)*(Lane+I*.6);
            }
            double Border=FMath::Min(Edge(R.S),Edge(R.S+60))-2.3;
            X=FMath::Clamp(X,-Border,Border);
            double Aim=FMath::Clamp((X-R.X)*3.8,-37.,37.);
            R.VX=Ease(R.VX,Aim,Dt,8.0);
            R.Bank=Ease(R.Bank,FMath::Clamp(R.VX*.011+Bend*.87,-.72,.72),Dt,6);R.Yaw=R.VX*.005;
            bool Attack=Trail||Finish-R.S<365||(FMath::Abs(Bend)<.17&&R.Charge>.43+Intent*.09);
            if(R.PadTime>0||R.Charge<.025||FMath::Abs(Bend)>.34)R.Burning=false;
            else if(Attack&&R.Charge>.13&&R.S>I*6)R.Burning=true;
            R.Charge=FMath::Clamp(R.Charge+Dt*(R.Burning?-.327:.084),0.,1.);
            bool Hot=R.Burning||R.PadTime>0;
            double Speed=Difficulty==0?111.:122.;
            double GoalV=(Hot?(Difficulty==0?145.:Difficulty==1?154.:160.):Speed)*Skill;
            if(Difficulty==1)GoalV-=1.+I*.94;
            double Target=GoalV+Tour[Route].Grade*(Difficulty==0?.45:1.28)-FMath::Abs(Bend)*(Difficulty==0?23.:13.)+(Trail?3.5:0.)+sin(R.S*.006+I)*1.2;
            double Accel=Hot?49.:FMath::Max(14.,37.-R.V*.16);
            R.V+=FMath::Clamp(FMath::Min(166.,Target)-R.V,-29*Dt,Accel*Dt);
            R.Jet=Ease(R.Jet,Hot?1.:0.,Dt,8.);
        }
        auto Crash=[&](double Dir,double Loss){
            if(R.Hit>0)return;
            R.Hit=.62;R.V*=1.-Loss;R.VX=Dir*24;
            if(I==0){Shake=.42;Pad=0;}
        };
        R.S+=R.V*Dt;R.X+=R.VX*Dt;
        double Divide=Island(R.S);
        if(FMath::Abs(R.X)<Divide){
            double Side=R.X<0?-1.:1.;
            if(R.VX*Side<-1.||(Divide<.8&&R.V>50))Crash(Side,.27);
            R.X=Divide*Side;R.VX=Side*FMath::Max(Side*R.VX,0.);
        }
        double Limit=Edge(R.S);
        if(FMath::Abs(R.X)>Limit){
            double D=R.X>0?-1.:1.;R.X=-D*Limit;
            if(R.VX*D<0&&R.V>10)Crash(D,.23);
            if(R.VX*D<0)R.VX=0;
        }
        for(auto A:Pillars){
            double DX=R.X-A.Y,DZ=U-A.X,MinDist=A.Z+3;
            if(DX*DX+DZ*DZ<MinDist*MinDist){
                double Sign=DX>=0?1.:-1.;Crash(Sign,.41);R.X=A.Y+Sign*sqrt(MinDist*MinDist-DZ*DZ);
            }
        }
        if(!I)for(auto A:Gates)if(U>=A.X-10&&U<A.X+11&&FMath::Abs(R.X-A.Y)<6&&R.S-LastPad>28){
            LastPad=R.S;Energy=FMath::Min(1.,Energy+.23);Pad=1.25;
        }
        for(double Ramp:Tour[Route].Jump)if(U<Ramp&&U+R.V*Dt>=Ramp&&R.V>80)R.VZ=14+R.V*.046+Tour[Route].Grade*.7;
        R.VZ-=Dt*34;R.Lift+=Dt*R.VZ;
        if(R.Lift<0){if(!I&&R.VZ<-8)Shake=.15;R.VZ=R.Lift=0;}
        if(R.S>=Finish){R.End=Timer-(R.S-Finish)/FMath::Max(.01,R.V);}
    }
    Place=1;
    for(int I=1;I<6;I++){
        auto& R=Runs[I];
        if(R.End>0?(P.End==0||R.End<P.End):R.S>P.S)Place++;
        if(R.End>0||FMath::Abs(R.S-P.S)>6.2)continue;
        double DX=R.X-P.X;
        if(FMath::Abs(DX)<6.3){
            double Dir=DX>0?1.:-1.,Sep=(6.3-FMath::Abs(DX))*.52;
            R.X+=Dir*Sep;P.X-=Dir*Sep;
            if(P.Hit<=0&&R.Hit<=0){
                R.VX+=Dir*14;P.VX-=Dir*14;(R.S>P.S?P.V:R.V)*=.94;
                P.Hit=R.Hit=.42;Shake=.22;
            }
        }
    }
    if(P.S>=L*Lap){
        Splits[Lap-1]=P.End>0?P.End:Timer;
        if(Lap<3)Lap++;
        else{
            Timer=P.End;Award();
            UE_LOG(LogTemp,Display,TEXT("Finished Dustwake: %.2f seconds, place %d"),Timer,Place);
            for(int Id=0;Id<6;Id++)UE_LOG(LogTemp,Display,TEXT("Pilot %d reached %.1fm at %.3f"),Id,Runs[Id].S,Runs[Id].End);
            if(Test)PlayerOwner->ConsoleCommand(TEXT("quit"));
        }
    }
}
void ADustHUD::MoveScene(double Dt){
    auto& P=Runs[0];
    for(auto& Detail:Rotors)Detail.Object->SetWorldRotation(Detail.Frame*FQuat(FVector::ForwardVector,Elapsed*Detail.Velocity));
    int LampIndex=0;
    double S=Wrap(P.S);
    for(auto& Span:Tour[Route].Bore){
        double Tunnel=Span[0],Exit=Span[1];
        if(S<Tunnel-135||S>Exit+45)continue;
        double First=Tunnel+15.+30.*FMath::Max(0.,floor((S-Tunnel-20.)/30.));
        for(double Post=First;Post<Exit&&LampIndex<10;Post+=30.)for(int Side:{-1,1}){
            auto* Light=Lamps[LampIndex++];
            Light->SetWorldLocation(At(Post,(Edge(Post)-1.2)*Side,9.04));
            Light->SetIntensity(float(860.*Tween((Post-S+42.)/36.)*Tween((S+114.-Post)/37.)));
            Light->SetVisibility(true);
        }
    }
    if(Route&&S>Tour[Route].Fork-70&&S<Tour[Route].Fork+680){
        double Start=Tour[Route].Fork;
        for(int J=0;J<14&&LampIndex<10;J++){
            double U=Start+139.+J*28.;
            if(U<S-50.||U>S+180.)continue;
            auto* Lamp=Lamps[LampIndex++];
            Lamp->SetWorldLocation(At(U,-(Island(U)+Edge(U))*.5,8.4));
            double Flux=Route==9||Route==7?510.:Route==5||Route==3||Route==6?710.:1250.;
            Lamp->SetIntensity(float(Flux*Tween((U-S+50.)/26.)*Tween((S+180.-U)/32.)));
            Lamp->SetVisibility(true);
        }
    }
    if(Route==5||Route==7||Route==9||Route==6){
        double First=50.*floor((S-80.)/50.)+20.;
        for(int J=0;J<6&&LampIndex<10;J++){
            double U=First+50.*J;
            double Side=(int(Wrap(U)/50.)%2)?1.:-1.;
            if(Bore(Wrap(U))||ForkRatio(U)>.01)continue;
            auto* Light=Lamps[LampIndex++];
            Light->SetWorldLocation(At(U,(Edge(U)-(Route==7?0.:4.))*Side,Route==7?4.7:10.));
            Light->SetIntensity(float((Route==7?1180.:1790.)*Tween((U-S+80.)/34.)*Tween((S+173.-U)/43.)));
            Light->SetVisibility(true);
        }
    }
    while(LampIndex<10)Lamps[LampIndex++]->SetVisibility(false);
    int Lit=0;
    for(int I=0;I<6;I++){
        auto& R=Runs[I];auto* Body=CastChecked<USceneComponent>(R.Body);
        double H=2.08+R.Lift+.11*sin(Elapsed*4+I*3)+.05*sin(Elapsed*7.1);
        if(Route)for(double Ramp:Tour[Route].Jump){
            double D=Wrap(R.S)-Ramp;if(D>=-30&&D<=12)H+=1.44*Tween((D+30.)/30.)*Tween((12.-D)/12.);
        }
        int ModelId=I==0?Installed:I==Installed?0:I;
        FVector Pos=At(R.S,R.X,H);
        FRotator Rot=Facing(R.S,R.X);
        Rot.Pitch+=R.VZ*.34+.5*cos(Elapsed*4+I);Rot.Yaw+=R.Yaw*57.2958;Rot.Roll=R.Bank*57.2958+1.4*cos(Elapsed*3+I);
        bool bShow=!I||(State!=0&&!R.End&&FMath::Abs(R.S-P.S)<800&&!(R.S<P.S-5&&R.S>P.S-20&&FMath::Abs(R.X-P.X)<5));
        Body->SetVisibility(bShow);Body->SetWorldLocationAndRotation(Pos,Rot);
        for(int J=0;J<2;J++){
            auto* Flame=CastChecked<USceneComponent>(R.Flame[J]);
            FVector Nozzle=Pos+Rot.RotateVector(FVector(-181,(J?1:-1)*(ModelId?226+ModelId*8.8:248),28));
            FRotator ExhaustAim=Rot;
            ExhaustAim.Pitch+=FMath::Sin(Elapsed*30.+J*12+I)*(.28+.65*R.Jet);
            ExhaustAim.Yaw+=R.VX*.065;
            ExhaustAim.Roll+=Elapsed*55.+J*37.;
            Flame->SetWorldLocationAndRotation(Nozzle,ExhaustAim);
            double Pulse=sin(Elapsed*61+J*2.4+I)+.47*sin(Elapsed*83+J*6.);
            double Length=.064+R.V*.0036+R.Jet*(1.51+.103*Pulse);
            double RadiusScale=.63+.17*R.Jet+.001*R.V+.034*Pulse;
            Flame->SetWorldScale3D(FVector(Length,RadiusScale,RadiusScale));
            if(bShow)if(auto* Mat=Cast<UMaterialInstanceDynamic>(CastChecked<UProceduralMeshComponent>(Flame)->GetMaterial(0)))
                Mat->SetScalarParameterValue(TEXT("Fade"),float(.19+.0012*R.V+.26*R.Jet+.046*Pulse));
            Flame->SetVisibility(bShow&&(R.V>18||R.Jet>.1));
            if(Corona.Num()==12){
                auto* Glow=CastChecked<UProceduralMeshComponent>(Corona[I*2+J]);
                bool bLit=bShow&&FMath::Abs(R.S-P.S)<163;
                Glow->SetVisibility(bLit);
                if(bLit){
                    Glow->SetWorldLocationAndRotation(Nozzle-Rot.Vector()*(11.+R.Jet*39.),Rot);
                    const double Radius=.99+R.V*.0037+R.Jet*.46;
                    Glow->SetWorldScale3D(FVector(1,1.58*Radius,Radius));
                    if(auto* Mat=Cast<UMaterialInstanceDynamic>(Glow->GetMaterial(0)))
                        Mat->SetScalarParameterValue(TEXT("Fade"),float(.053+.00037*R.V+.122*R.Jet+.013*cos(Elapsed*43+I)));
                }
            }
            if(!I){Fire[J]->SetWorldLocation(Nozzle-Rot.Vector()*(82.+P.Jet*110.));Fire[J]->SetIntensity(float(1.26+P.V*.043+P.Jet*(24.+4.*sin(Elapsed*56+J))));}
        }
        if(I&&bShow&&Lit<4&&FMath::Abs(R.S-P.S)<95){
            auto* Lamp=MarkerLights[Lit++];
            Lamp->SetLightColor(Dust::JetHue(I,FLinearColor(.067f,.57f,1.f)));
            Lamp->SetVisibility(true);
            Lamp->SetWorldLocation(Pos-Rot.Vector()*(202.+R.Jet*80.));
            Lamp->SetIntensity(float(3.+R.V*.065+R.Jet*34.));
        }
        if(Dust.Num()&&bShow&&R.V>14&&R.Lift<2.8&&R.S>P.S-11&&R.S<P.S+155){
            DustBudget[I]+=Dt*FMath::Clamp(.6*R.V+16.,26.,102.);
            while(DustBudget[I]>=1.){
                DustBudget[I]-=1.;
                int K=Particle++%Dust.Num();
                double Direction=(FMath::FRand()<.5?-1.:1.);
                double Back=FMath::FRandRange(1.8f,4.8f)+DustBudget[I]*1.1;
                double Lateral=Direction*FMath::FRandRange(1.42f,3.06f);
                Dust[K]->SetWorldLocation(At(R.S-Back,R.X+Lateral,.36+FMath::FRandRange(.0f,.38f)));
                Dust[K]->SetVisibility(true);DustLife[K]=1.;
                DustWidth[K]=FMath::FRandRange(.72f,1.32f)*float(1.+.24*R.Jet);
                DustSpin[K]=FMath::FRandRange(-180.f,180.f);
                DustVelocity[K]=Rot.RotateVector(FVector(-FMath::FRandRange(134.f,390.f),Direction*(435.+157.*R.Jet)+R.VX*22.,FMath::FRandRange(93.f,247.f)));
            }
        }
    }
    while(Lit<4)MarkerLights[Lit++]->SetVisibility(false);
    SmoothX=Ease(SmoothX,P.X,Dt,6.9);Roll=Ease(Roll,P.Bank,Dt,4.7);SmoothedJet=Ease(SmoothedJet,P.Jet,Dt,P.Jet>SmoothedJet?7.6:3.85);
    if(Route&&Island(P.S)>0){
        double Side=P.X<0?-1.:1.;
        double Rail=FMath::Max(Island(P.S),Island(P.S-16.));
        SmoothX=Side*FMath::Clamp(SmoothX*Side,Rail+.45,Edge(P.S));
    }
    if(Demo)SmoothX=P.X;
    const double Rush=Tween(SmoothedJet)*Tween(P.V/85.);
    const double Cruise=Tween(P.V/125.);
    FRotator Ahead=Facing(P.S,SmoothX);
    FVector Eye=At(P.S,SmoothX,6.41+P.Lift*.92+P.V*.0055)-Ahead.Vector()*(1220+FMath::Min(P.V,125.)*.76+Rush*58.);
    FVector Target=At(P.S+14,P.X*.8+SmoothX*.2+P.Yaw*3,2.97+P.Lift*.64);
    double M=State==0?1.:State==1?Tween((Remaining-1.32)/1.93):0.;
    if(M>0){
        double A=-.72+.117*sin(Elapsed*.36);
        Eye=FMath::Lerp(Eye,At(0,sin(A)*11.8,4.8+.4*sin(Elapsed*.48))+FVector(-cos(A)*1115,0,0),M);
        Target=FMath::Lerp(Target,FVector(230,-335,321),M);
    }
    if(!State){
        double A=(Page==Garage?-.89+.74*sin(Elapsed*.37):-.71+.16*sin(Elapsed*.3));
        double Radius=Page==Garage?12.7:13.3;
        Eye=At(0,sin(A)*Radius,5.9+.6*sin(Elapsed*.43))+FVector(-cos(A)*Radius*100,0,0);
        Target=At(0,0,2.25)+FVector(sin(A),-cos(A),0)*444.;
    }
    if(Save.Bumps)Eye+=FMath::VRand()*Shake*47;
    FRotator View=(Target-Eye).Rotation();View.Roll=Roll*10.6;
    Camera->SetActorLocationAndRotation(Eye,View);
    // Widen the virtual lens on thrust and ease back as the turbines spool down.
    const double Lens=18./tan(FMath::DegreesToRadians((82.+11.4*Cruise-M*5.)*.5));
    Camera->GetCameraComponent()->SetFieldOfView(float(2.*FMath::RadiansToDegrees(atan(18./(Lens*(1.-.135*Rush))))));
    auto& Grade=Camera->GetCameraComponent()->PostProcessSettings;
    Grade.BloomIntensity=float(.68+Rush*.16+FMath::Max(Pad-1.,0.)*1.05);
    Grade.LensFlareIntensity=Route&&Island(P.S)>2.?.035f:.12f;
    // Unreal uses object velocities. The chase subject stays near screen center
    // while the fast-moving track edges streak past the lens.
    Grade.AutoExposureBias=!Route?-.68f:Route==6||Route==7?.58f:Route==5||Route==9?.43f:-.41f;
    Grade.MotionBlurAmount=State==2&&Save.Blur?float(.094*Cruise+.186*Rush):0.f;
    Grade.MotionBlurMax=float(1.62+1.45*Rush);
    Grade.bOverride_MotionBlurTargetFPS=true;Grade.MotionBlurTargetFPS=60;
    Grade.bOverride_SceneFringeIntensity=true;Grade.SceneFringeIntensity=float(Shake*1.2);
    // Persistent wisps slide along the bases of the cliffs. Recycle each
    // cloud only after it has fallen behind the camera.
    int First=FMath::FloorToInt(P.S/32.);
    for(int I=0;I<Drift.Num();I++){
        int Cell=First+(I-First%Drift.Num()+Drift.Num())%Drift.Num();
        double Z=Cell*32.+11.+sin(Cell*89.)*8.;
        double Distance=Z-P.S,Side=sin(Cell*83.4)>0?1.:-1.;
        double Track=Wrap(Z);
        bool Active=Distance>1.&&Distance<335.&&!Bore(Track);
        auto* Wisp=CastChecked<UProceduralMeshComponent>(Drift[I]);
        Wisp->SetVisibility(Active);if(!Active)continue;
        double Wind=sin(Cell*43.+Elapsed*.63);
        Wisp->SetWorldLocationAndRotation(At(Z,Side*(Edge(Z)-3.+Wind*4.7),1.9+Wind),View);
        Wisp->SetWorldScale3D(FVector(1.,18.+Wind*5.,4.7+sin(Cell*77.)*1.76));
        if(auto* MI=Cast<UMaterialInstanceDynamic>(Wisp->GetMaterial(0)))
            MI->SetScalarParameterValue(TEXT("Fade"),float(Route==4||Route==8?.24:Route==5||Route==9?.061:.18)*float((1.+.38*Wind)*Tween(Distance/45.)*Tween((330.-Distance)/130.)));
    }
    for(int I=0;I<Dust.Num();I++)if(DustLife[I]>0){
        DustLife[I]=FMath::Max(0.,DustLife[I]-Dt*1.09);
        Dust[I]->AddWorldOffset(DustVelocity[I]*Dt);
        DustVelocity[I]*=exp(-Dt*1.84);
        FRotator FacingCamera=View;FacingCamera.Roll+=DustSpin[I]*(1.-DustLife[I])*.39;
        Dust[I]->SetWorldRotation(FacingCamera);
        double Spread=DustWidth[I]*(1.43+(1.-DustLife[I])*5.6);
        Dust[I]->SetWorldScale3D(FVector(1,Spread*1.31,Spread*.76));
        if(auto* MI=Cast<UMaterialInstanceDynamic>(CastChecked<UProceduralMeshComponent>(Dust[I])->GetMaterial(0)))MI->SetScalarParameterValue(TEXT("Fade"),float((!Route?.87:Route==5||Route==9?.125:Route==3?.28:Route==8?.54:.74)*DustLife[I]*DustLife[I]*Tween((1.-DustLife[I])*23.)));
        if(DustLife[I]==0)Dust[I]->SetVisibility(false);
    }
}
void ADustHUD::DrawHUD(){
    Super::DrawHUD();if(!Canvas||CaptureView)return;
    float W=Canvas->SizeX,H=Canvas->SizeY,S=FMath::Min(W/1600.f,H/900.f);
    FLinearColor Milk(1,.96f,.83f),Orange(1,.18f,.035f),Cyan(.155f,1,.86f),Dark(.005f,.011f,.021f,.84f);
    auto Label=[&](FString Txt,float X,float Y,float Height,FLinearColor Color,bool Center=false){
        int32 Pt=FMath::Max(8,FMath::RoundToInt(Height*S*.66f));
        auto& Face=Typefaces.FindOrAdd(Height>=28?-Pt:Pt);
        if(!Face.IsValid()){
            UFont* F=NewObject<UFont>(this);
            F->FontCacheType=EFontCacheType::Runtime;
            F->LegacyFontSize=Pt;
            F->GetMutableInternalCompositeFont()=FCompositeFont(NAME_None,FPaths::EngineContentDir()/(Height>=28?TEXT("Slate/Fonts/Roboto-BlackItalic.ttf"):TEXT("Slate/Fonts/Roboto-Bold.ttf")),EFontHinting::Default,EFontLoadingPolicy::LazyLoad);
            Face.Reset(F);
        }
        UFont* Font=Face.Get();
        FCanvasTextItem Item(FVector2D(FMath::RoundToFloat(X),FMath::RoundToFloat(Y)),FText::FromString(Txt),Font,Color);
        Item.EnableShadow(FLinearColor(0,0,0,.54f),FVector2D(S,1.7*S));Item.bCentreX=Center;Canvas->DrawItem(Item);
    };
    auto Shade=[&](bool Vert,float Size,float Opacity,bool Reverse=false){
        int Len=FMath::CeilToInt(Size);
        for(int I=0;I<Len;I+=4){
            float F=1.f-I/float(Len);
            float Alpha=Opacity*F*F*(3.f-2.f*F);
            DrawRect(FLinearColor(.002f,.007f,.017f,Alpha),Vert?0.f:float(I),Vert?(Reverse?H-I-4:float(I)):0.f,Vert?W:4.f,Vert?4.f:H);
        }
    };
    if(!Ready){Label(TEXT("Missing circuit data"),W/2,H*.45f,30,Orange,true);return;}
#include "Interface.inl"
    auto& P=Runs[0];
    Shade(true,H*.165f,.55f);Shade(true,H*.195f,.39f,true);
    const FLinearColor Gold(1,.805f,.364f),Glass(.005f,.024f,.039f,.72f);
    auto Third=[&](float X,const FString& Value,const FString& Key){
        Label(Value,X,H*.037f,37,Milk,true);
        Label(Key,X,H*.037f+43*S,14,Gold,true);
        DrawLine(X-38*S,H*.037f+64*S,X+38*S,H*.037f+64*S,FLinearColor(1,.91f,.66f,.46f),S);
    };
    Third(W*.104f,FString::Printf(TEXT("%d / 6"),Place),TEXT("POSITION"));
    Third(W*.5f,Clock(Timer),TEXT("RACE TIME"));
    Third(W*.896f,FString::Printf(TEXT("%d / 3"),Lap),TEXT("LAP"));
    if(State==1||Timer<.73){
        int N=FMath::CeilToInt(Remaining);
        if(N<=3)Label(State==1?FString::FromInt(N):TEXT("GO"),W/2,H*.172f,98,Milk,true);
    }else if(Lap>1&&Timer-Splits[Lap-2]<2.65){
        double Last=Splits[Lap-2]-(Lap==3?Splits[0]:0.);
        FString Caption=(Lap==3?TEXT("FINAL LAP    /    "):TEXT("LAP TWO    /    "))+Clock(Last);
        DrawRect(Glass,W/2-171*S,H*.156f,342*S,(Lap==3?70:42)*S);
        Label(Caption,W/2,H*.156f+7*S,23,Milk,true);
        if(Lap==3){
            double Diff=Last-Splits[0];
            Label(FString::Printf(TEXT("%+.2f S    VS    LAP 1"),Diff),W/2,H*.156f+39*S,18,Diff<=0?Cyan:Gold,true);
        }
    }else if(Pad>.65){
        DrawRect(Glass,W/2-110*S,H*.183f,220*S,40*S);
        Label(TEXT("BOOST STRIP"),W/2,H*.183f+7*S,22,Cyan,true);
    }
    if(Route&&State==2){
        double D=Wrap(P.S),Fork=Tour[Route].Fork-D;
        bool Jump=false;
        for(double Slope:Tour[Route].Jump)if(Slope>D&&Slope-D<180)Jump=true;
        if((Fork>0&&Fork<250)||Jump){
            DrawRect(Glass,W*.5f-111*S,H*.741f,222*S,33*S);
            Label(Jump?TEXT("JUMP AHEAD"):TEXT("CHOOSE A LANE"),W*.5f,H*.741f+5*S,20,Gold,true);
        }
    }
    TArray<FVector2D,TInlineAllocator<5>> Nameplates;
    for(int I=1;I<6;I++){
        auto& R=Runs[I];if(R.S-P.S<10||R.S-P.S>105||R.End)continue;
        if(P.X*R.X<0&&Island(P.S+(.5*(R.S-P.S)))>1.)continue;
        FVector P2=Project(At(R.S,R.X,5.8+R.Lift));
        static const TCHAR* Names[]={TEXT(""),TEXT("VEGA"),TEXT("RUNE"),TEXT("NOVA"),TEXT("ORI"),TEXT("TAL")};
        if(P2.Z>0&&P2.Y>H*.15f&&P2.Y<H*.67f){
            bool Covered=false;
            for(FVector2D T:Nameplates)if(FMath::Abs(T.X-P2.X)<98*S&&FMath::Abs(T.Y-P2.Y)<33*S)Covered=true;
            if(Covered||(State==1&&FMath::Abs(P2.X-W*.5)<89*S&&P2.Y<H*.32f))continue;
            Nameplates.Emplace(P2.X,P2.Y);
            DrawRect(Glass,P2.X-47*S,P2.Y-23*S,94*S,24*S);
            Label(Names[I],P2.X,P2.Y-20*S,15,Milk,true);
            DrawLine(P2.X-4*S,P2.Y+4*S,P2.X,P2.Y+8*S,Gold,2*S);
            DrawLine(P2.X,P2.Y+8*S,P2.X+4*S,P2.Y+4*S,Gold,2*S);
        }
    }
    // Only impacts produce screen-space sparks. Boost uses the chase camera.
    if(Shake>.16)for(int I=0;I<26;I++){
        float T=.46f-float(Shake),Side=I%2?1.f:-1.f;
        float SX=W*(.5f+Side*(.11f+T*(.27f+(I%7)*.16f))),SY=H*(.72f+T*(.7f*FMath::Sin(I*12.3f)+.43f));
        DrawLine(SX,SY,SX+Side*22*S,SY+12*S,FLinearColor(1,.54f,.06f,float(Shake*2)),2*S);
    }
    float X=W*.894f,Y=H*.842f;
    for(int I=0;I<60;I++){
        float A=(.77f+I*.0244f)*UE_PI,B=A+.021f*UE_PI;
        float R=94*S;
        FLinearColor Col=I<60*P.V/(160.+JetBonus[Installed]+Save.Mods[Installed][2]*2.)?(P.Jet>.5?Cyan:Gold):FLinearColor(.09f,.14f,.2f,.68f);
        DrawLine(X+R*cos(A),Y+R*sin(A),X+R*cos(B),Y+R*sin(B),Glass,8*S);
        DrawLine(X+R*cos(A),Y+R*sin(A),X+R*cos(B),Y+R*sin(B),Col,4*S);
    }
    Label(FString::FromInt(FMath::RoundToInt(P.V*2.2369363)),X,Y-44*S,59,Milk,true);
    Label(TEXT("MPH"),X,Y+20*S,15,Milk,true);
    for(int I=0;I<12;I++){
        DrawRect(Glass,X+(I*11-65)*S,Y+49*S,10*S,9*S);
        DrawRect(Lock>0?Orange:Cyan,X+(I*11-65)*S,Y+49*S,10*S*FMath::Clamp(float(Energy*12-I),0.f,1.f),9*S);
    }
    Label(Lock>0?TEXT("COOLING"):TEXT("BOOST"),X,Y+64*S,14,Milk,true);
    FBox2D Bounds(ForceInit);
    for(int I=0;I<6000;I+=30)Bounds+=FVector2D(Path[I].Y,-Path[I].X);
    FVector2D C=Bounds.GetCenter(),Origin(W*.108,H*.832);
    double K=185*S/Bounds.GetSize().GetMax();
    auto MapPoint=[&](int I){return Origin+(FVector2D(Path[I].Y,-Path[I].X)-C)*K;};
    for(int Pass=0;Pass<2;Pass++)for(int I=0;I<6000;I+=30){
        auto A=MapPoint(I),B=MapPoint(I+30);
        DrawLine(A.X,A.Y,B.X,B.Y,Pass?(I<Wrap(P.S)?Gold:Milk):Glass,(Pass?2.5f:7.f)*S);
    }
    for(int I=5;I>=0;I--){
        auto Q=MapPoint(int(Wrap(Runs[I].S)));
        DrawRect(Glass,Q.X-6*S,Q.Y-6*S,12*S,12*S);
        DrawRect(I?Milk:Cyan,Q.X-4*S,Q.Y-4*S,8*S,8*S);
        if(!I)DrawLine(Q.X,Q.Y,Q.X+14*S*sin(Angle(P.S)),Q.Y-14*S*cos(Angle(P.S)),Cyan,4*S);
    }
    if(Shake>.16)DrawRect(FLinearColor(1,.18f,0,float(Shake-.16)*.58f),0,0,W,H);
}
