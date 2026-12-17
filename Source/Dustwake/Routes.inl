// Geometry is built in 300 m sections for visibility culling. All helpers use
// metres until upload. Each run is deterministic, including roadside details.
struct FRouteBatch {
    TArray<FVector> Points,Normals;
    TArray<FVector2D> UV;
    TArray<FProcMeshTangent> Tans;
    TArray<FLinearColor> Colors;
    TArray<int32> Index;
    // One shared vertex per sample. Triangles use clockwise front faces in UE.
    struct FSample { FVector P; FVector2D Tex; FLinearColor Tint; };
    template<class Generator>
    void Grid(int NX,int NY,bool Reverse,bool WrapEnds,Generator Sample){
        int Base=Points.Num(),Stride=NX+1;
        int Count=Stride*(NY+1);
        Normals.AddUninitialized(Count);
        for(int J=0;J<=NY;J++)for(int I=0;I<=NX;I++){
            auto V=Sample(double(I)/NX,double(J)/NY);
            Points.Add(V.P*100.);UV.Add(V.Tex);Colors.Add(V.Tint);
        }
        for(int J=0;J<=NY;J++)for(int I=0;I<=NX;I++){
            int K=Base+I+J*Stride;
            int Left=I?K-1:WrapEnds?K+NX-1:K,Right=I<NX?K+1:WrapEnds?K-NX+1:K;
            int A=J?K-Stride:K,D=J<NY?K+Stride:K;
            FVector Dx=Points[Right]-Points[Left],Dy=Points[D]-Points[A];
            FVector N=(Reverse?(Dy^Dx):(Dx^Dy)).GetSafeNormal();
            if(N.IsNearlyZero())N=FVector::UpVector;
            Normals[K]=N;
            FVector2D Tx=UV[Right]-UV[Left],Ty=UV[D]-UV[A];
            if(WrapEnds&&(!I||I==NX))Tx=2.*(I?UV[K]-UV[K-1]:UV[K+1]-UV[K]);
            double Det=Tx.X*Ty.Y-Tx.Y*Ty.X;
            FVector Axis=(Dx*Ty.Y-Dy*Tx.Y).GetSafeNormal()*(Det<0?-1.:1.);
            if(Axis.IsNearlyZero())Axis=Dx.GetSafeNormal();
            Tans.Emplace(Axis,(Det<0)!=Reverse);
            if(I==NX||J==NY)continue;
            if(!Reverse)Index.Append({K,K+Stride+1,K+1,K,K+Stride,K+Stride+1});
            else Index.Append({K,K+1,K+Stride+1,K,K+Stride+1,K+Stride});
        }
    }
    void Box(FVector P,FVector X,FVector Y,FVector Z,FLinearColor C){
        if(((X^Y)|Z)<0)Y=-Y;
        for(int J=0;J<3;J++){
            Face(P+Z-X-Y,P+Z+X-Y,P+Z+X+Y,P+Z-X+Y,C);
            Face(P-Z-X+Y,P-Z+X+Y,P-Z+X-Y,P-Z-X-Y,C);
            FVector A=X;X=Y;Y=Z;Z=A;
        }
    }
    void Face(FVector A,FVector B,FVector C,FVector D,FLinearColor Col,double Tile=6.,bool Ground=false){
        int N=Points.Num();
        FVector Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
        FVector Axis=(B-A).GetSafeNormal();
        if(Ground){
            if(Normal.Z<0)Normal*=-1;
            Axis=FVector::VectorPlaneProject(FVector::ForwardVector,Normal).GetSafeNormal();
        }
        for(FVector V:{A,B,C,D}){
            Points.Add(V*100.);Normals.Add(Normal);Tans.Emplace(Axis,false);
            Colors.Add(Col);
            if(Ground){
                double U=V.X+.8*sin(.073*V.Y+.023*V.X),W=V.Y+.7*sin(.065*V.X-.034*V.Y);
                UV.Emplace((.94*U+.34*W)/Tile,(.94*W-.34*U)/Tile);
            }else UV.Emplace(((V-A)|Axis)/Tile,((V-A)|(Normal^Axis))/Tile);
        }
        if(Ground&&((B-A)^(D-A)).Z<0)Index.Append({N,N+1,N+2,N,N+2,N+3});
        else Index.Append({N,N+2,N+1,N,N+3,N+2});
    }
};
void ADustHUD::LoadCourse(int Id){
    if(Route==Id)return;
    for(auto* PartMesh:CourseMesh){
        // Release CPU-side terrain arrays immediately even between fast restarts.
        PartMesh->UnregisterComponent();
        PartMesh->ClearAllMeshSections();
        PartMesh->DestroyComponent();
    }
    CourseMesh.Reset();Rotors.Reset();
    for(auto* Piece:HomeMesh)Piece->SetVisibility(!Id);
    Route=Id;
    // Wake tint follows local surface. The nozzle sprites keep their ship colors.
    static const uint32 Hues[]={0xeac59d,0xf0e6db,0xbfae88,0x967261,0xe2f3ff,0x7f94b2,0xeaba84,0xac93d1,0xd2ebff,0x7bbed4};
    for(auto* CloudSet:{&Dust,&Drift})for(int I=0;I<CloudSet->Num();I++){
        auto* C=CastChecked<UProceduralMeshComponent>((*CloudSet)[I]);
        auto Section=*C->GetProcMeshSection(0);
        auto Col=Id?RGB(Hues[Id])*(I%3?.84f:.59f):I%3==0?FLinearColor(.62f,.42f,.245f):FLinearColor(.842f,.607f,.374f);
        for(auto& Vert:Section.ProcVertexBuffer)Vert.Color=Col.ToFColor(false);
        C->SetProcMeshSection(0,Section);
    }
    if(!Id){Path=HomePath;Gates=HomeGates;Pillars=HomePillars;}
    else GenerateRoute();
    auto& V=Tour[Id];
    KeyLight->SetWorldRotation(FRotator(-V.Sun,V.Azimuth,0));
    KeyLight->SetIntensity(V.Sun<8?5.6f:11.1f);
    KeyLight->SetLightColor(!Id?FLinearColor(1,.855f,.682f):Id==4||Id==8?RGB(0xbadfff):Id==5||Id==7||Id==9?RGB(0x839dff):V.Sun<20?RGB(0xffb472):RGB(0xfff2de));
    Fog->SetFogDensity(Id==8?.054f:Id==7?.053f:Id==1?.029f:.037f);
    Fog->SetFogInscatteringColor(!Id?FLinearColor(.56f,.64f,.74f):RGB(V.Sun<8?V.Stone:Id==8?0x97b2ca:0xb4bed4));
    for(auto* Bulb:Lamps)Bulb->SetLightColor(Id?RGB(V.Beacon):FLinearColor(1.f,.438f,.137f));
}
void ADustHUD::GenerateRoute(){
    double StartTime=FPlatformTime::Seconds();int32 FaceCount=0;
    const auto& V=Tour[Route];
    Path.Reset();Gates.Reset();Pillars.Reset();
    FVector Centre=FVector::ZeroVector;
    for(int I=0;I<=6000;I++){
        double Phase=I*UE_DOUBLE_PI/3000.,A=Angle(I+.5);
        Centre.Z=V.Rise*(.53-.43*cos(Phase*2)-.1*cos(Phase*(3+Route%4)));
        Path.Add(Centre);Centre+=FVector(cos(A),sin(A),0);
    }
    Path[6000]=Path[0];
    for(int J=0;J<9;J++){
        double S=290.+J*647+Route*9;
        if(ForkRatio(S)>.01)continue;
        Gates.Emplace(S,Edge(S)*((J+Route)%3-1)*.49,0.);
    }
    Gates.Emplace(V.Fork+215.,-29.,0.);Gates.Emplace(V.Fork+405.,29.,0.);
    for(int J=0;J<2+V.Grade;J++){
        double S=580+J*765+Route*23;
        if(ForkRatio(S)>0||Bore(S)||FMath::Abs(S-V.Jump[0])<150||FMath::Abs(S-V.Jump[1])<150||FMath::Abs(S-V.Jump[2])<150)continue;
        Pillars.Emplace(S,Edge(S)*((J%2)?.38:-.38),2.9);
    }
    FRandomStream Rand(114715+Route);
    auto Random=[&](double Lo,double Hi){return Lo+(Hi-Lo)*Rand.FRand();};
    auto Pos=[&](double S,double X,double Z){return At(S,X,Z)*.01;};
    auto Road=RGB(V.Road),Stone=RGB(V.Stone),Glow=RGB(V.Beacon),Steel=RGB(0x535865),Ink=RGB(0x262c38),White=RGB(0xe0e5df);
    bool Tech=Route==5||Route>=8||Route==3,OpenSea=Route==8;
    const FVector Up=FVector::UpVector;
    for(int Block=0;Block<6000;Block+=300){
        FRouteBatch B[8];
        auto Upload=[&](bool Shadows,float Range){
            auto* Mesh=Part<UProceduralMeshComponent>(Stage);
            Mesh->SetCanEverAffectNavigation(false);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);Mesh->SetCastShadow(Shadows);CourseMesh.Add(Mesh);
            if(Range>0)Mesh->SetCullDistance(Range*100.f);
            for(int I=0;I<8;I++)if(B[I].Points.Num()){
                auto& Batch=B[I];FaceCount+=Batch.Index.Num()/3;
                Mesh->CreateMeshSection_LinearColor(I,Batch.Points,Batch.Index,Batch.Normals,Batch.UV,Batch.Colors,Batch.Tans,false,false);
                Mesh->SetMaterial(I,Surfaces[I]);
                Batch=FRouteBatch();
            }
        };
        auto Beam=[&](int Mat,FVector A,FVector D,double R,double Top,FLinearColor Col,int N=8){
            FVector Z=(D-A).GetSafeNormal(),X,Y;Z.FindBestAxisVectors(X,Y);
            if(((X^Y)|Z)<0)Y=-Y;
            for(int I=0;I<N;I++){
                double T=I*2.*UE_DOUBLE_PI/N,T1=(I+1)*2.*UE_DOUBLE_PI/N;
                FVector E=X*cos(T)+Y*sin(T),F=X*cos(T1)+Y*sin(T1);
                B[Mat].Face(A+E*R,A+F*R,D+F*Top,D+E*Top,Col);
                if(Top>.1)B[Mat].Face(D,D+E*Top,D+F*Top,D+F*Top,Col);
            }
        };
        auto Strip=[&](int Mat,double S,double T,double X,double Y,double Z,double Width,FLinearColor Col){
            B[Mat].Face(Pos(S,X-Width,Z),Pos(T,Y-Width,Z),Pos(T,Y+Width,Z),Pos(S,X+Width,Z),Col,7,true);
        };
#include "Landscape.inl"
        for(double S=Block;S<Block+300;S+=5){
            double T=S+5,W=Edge(S)+4,Q=Edge(T)+4;
            int Tunnel=Bore(S+2.);
            for(int Side:{-1,1}){
                double A=W*Side,D=Q*Side;
                Strip(0,S,T,A-Side*1.3,D-Side*1.3,.08,.31,White);
                if(int(S)%20<10)Strip(6,S,T,A-Side*1.3,D-Side*1.3,.14,.105,Glow);
                if(Tech||Tunnel){
                    B[3].Face(Pos(S,A,0),Pos(T,D,0),Pos(T,D,1.3),Pos(S,A,1.3),Steel);
                    Strip(6,S,T,A,D,1.31,.12,Glow);
                }
                if(int(S)%25==0){
                    auto Pole=Pos(S,A,0);
                    Beam(3,Pole-Up,Pole+Up*3,.29,.18,Steel,6);
                    Beam(6,Pole+Up*3,Pole+Up*4,.2,.2,Glow,6);
                }
                if(Island(S)+Island(T)>.01){
                    double F=Side*FMath::Max(.1,Island(S)-2.7),G=Side*FMath::Max(.1,Island(T)-2.7);
                    double H=1.+12.*ForkRatio(S),K=1.+12.*ForkRatio(T);
                    B[Tech?3:2].Face(Pos(S,F,0),Pos(T,G,0),Pos(T,G,K),Pos(S,F,H),Stone);
                    B[2].Face(Pos(S,F,H),Pos(T,G,K),Pos(T,0,K),Pos(S,0,H),Stone);
                    Strip(6,S,T,F+Side*.4,G+Side*.4,.22,.38,Glow);
                    Beam(6,Pos(S,F+Side*.1,1.45),Pos(T,G+Side*.1,1.45),.16,.16,Glow,4);
                }
            }
#include "Galleries.inl"
            if(Tunnel){
                bool Vault=Route==4||Route==7||Route==6||Route==9||(Route==2&&Tunnel==2);
                int Seg=Vault?30:7;
                auto Arch=[&](double U,int I){
                    double A=I*UE_DOUBLE_PI/Seg;
                    double Offset=Vault?cos(A):FMath::Clamp(1.6*cos(A),-1.,1.);
                    double Z=Vault?sin(A)*23.:FMath::Min(1.,sin(A)*1.23)*17.;
                    if((Route==4||Route==7)&&I&&I<Seg)Z+=1.6*sin(U*.21+I*37.);
                    return Pos(U,Offset*(Edge(U)+5.),Z-.45);
                };
                for(int I=0;I<Seg;I++){
                    auto A=Arch(S,I),D=Arch(S,I+1);
                    bool Rib=int(S)%20==0;
                    if(Route!=1||Tunnel==2||int(S)%15!=0)
                        B[Vault&&Route!=9?2:3].Face(A,Arch(T,I),Arch(T,I+1),D,Stone,11);
                    if(Rib)Beam(3,A,D,.52,.52,Route==6?Road:Steel,6);
                    if(I==(Vault?4:2)||I==Seg-(Vault?4:2))Beam(6,A-Up*.34,Arch(T,I)-Up*.34,.2,.2,Glow,5);
                }
                // Recessed wall runners, mechanical braces, rock buttresses and ceiling fixtures.
                auto Cross=(Pos(S,1,0)-Pos(S,0,0)),Ahead=Cross^Up;
                for(int Dir:{-1,1}){
                    double Offset=(W-1.3)*Dir;
                    auto U0=Pos(S,Offset,0),U1=Pos(T,(Q-1.3)*Dir,0.);
                    if(Route==6||Route==2){
                        if(int(S)%15==0){
                            auto Column=U0+Cross*Dir*1.62;
                            auto Body=Route==2?RGB(0x5f3926):RGB(0xbb8047);
                            Beam(2,Column-Up*2.,Column+Up*12.,1.33,.97,Body,Route==2?5:14);
                            for(double H:{.7,1.5,9.3,10.2})Beam(0,Column+Up*H,Column+Up*(H+.49),1.46,1.46,RGB(0xa47532),10);
                            Beam(2,Column+Up*7.1,Column+Up*14.-Cross*(Dir*8.3),.74,.74,Body,6);
                            Beam(6,Column+Up*5.5-Cross*Dir*1.18,Column+Up*8.3-Cross*Dir*1.18,.154,.154,Glow,5);
                        }
                    }else if(Route==4||Route==7){
                        if(int(S)%10==0){
                            auto Tip=Pos(S,Dir*(W-7.),15.8);
                            for(int J=0;J<4;J++){
                                auto Root=Tip+Up*2.+Ahead*J*.78;
                                auto End=Root-Up*Random(2.,5.7)+Cross*Random(-1.1,1.1);
                                Beam(0,Root,End,Random(.55,1.43),.047,Route==4?RGB(0x9ed5ef):Stone,6);
                                if(Route==7)Beam(6,End,End-Up*.84,.1,.016,Glow,4);
                            }
                        }
                    }else{
                        for(int J=0;J<3;J++){
                            auto A0=U0+Up*(2.17+J*.68),A1=U1+Up*(2.17+J*.68);
                            Beam(3,A0,A1,.24,.24,J==1?Steel:Ink,7);
                            if(J==1)Beam(0,A0,A0+(A1-A0)*.11,.31,.31,White,7);
                        }
                        if(int(S)%15==0){
                            auto Base=U0+Up*5.;
                            B[3].Box(Base,Cross*.68,Ahead*1.16,Up*4.7,Steel);
                            B[6].Box(Base-Cross*(Dir*.73),Cross*.12,Ahead*.26,Up*2.22,Glow*.73f);
                        }
                        if(int(S)%30<15){
                            double H=Vault?20.15:15.5;
                            Beam(3,Pos(S,Dir*6.,H),Pos(T,Dir*6.,H),.68,.68,Steel,6);
                            Beam(6,Pos(S,Dir*6.,H-.61),Pos(T,Dir*6.,H-.61),.17,.17,MixColor(Glow,White,.33),6);
                        }
                    }
                }
            }
            if(S==0||(!Tunnel&&int(S)%500==0)||(Route==9&&!Tunnel&&int(S)%100==0)){
                auto A=Pos(S,-W-1,0),D=Pos(S,W+1,0);
                for(auto Foot:{A,D}){
                    Beam(3,Foot-Up*3,Foot+Up*18,1.6,.97,Steel);
                    Beam(6,Foot+Up*10,Foot+Up*13,1.07,1.07,Glow);
                }
                Beam(3,A+Up*17,D+Up*17,1.28,1.28,Ink);
                Beam(6,A+Up*15.7,D+Up*15.7,.24,.24,S?Glow:White);
                auto Cross=(D-A).GetSafeNormal(),Front=Cross^Up;
                auto CentreLine=(A+D)*.5+Up*17.;
                B[3].Box(CentreLine,Cross*(W+2.),Front*1.1,Up*1.16,Ink);
                B[0].Box(CentreLine+Up*1.18,Cross*(W+2.3),Front*1.35,Up*.18,Steel);
                for(int Dir:{-1,1}){
                    auto Foot=Dir>0?D:A;
                    Beam(3,Foot+Up*9.,Foot+Up*17.-Cross*Dir*7.,.53,.53,Steel,8);
                    for(int K=0;K<7;K++){
                        auto Start=Foot-Cross*Dir*(4.+K*1.42)+Up*16.41-Front*1.28;
                        Beam(6,Start,Start+Up*1.18-Cross*Dir*.69,.22,.22,Glow,4);
                    }
                    for(int J=0;J<4;J++){
                        auto Band=Foot+Up*(J*2.+1.);
                        Beam(0,Band,Band+Up*.51,1.69,1.69,J%2?White:Steel,10);
                    }
                }
                if(!S){
                    for(int J=-2;J<=2;J++){
                        auto P=CentreLine-Front*1.44+Cross*(J*2.13);
                        Beam(3,P,P-Front*.32,.91,.91,Steel,12);
                        Beam(6,P-Front*.34,P-Front*.41,.68,.68,RGB(0x35ee97),12);
                    }
                }
                if(!S)for(int I=0;I<32;I++)for(int J=0;J<2;J++)
                    Strip(0,J*1.8,(J+1)*1.8,-W+(I+.5)*W/16.,-W+(I+.5)*W/16.,.15,W/32.,(I+J)%2?White:Ink);
            }
        }
        if(V.Fork>=Block&&V.Fork<Block+300){
            for(int Dir:{-1,1}){
                double U=V.Fork+47;
                for(int I=0;I<3;I++){
                    auto A=Pos(U,Dir*(.18+1.14*I),3.25);
                    for(int Side:{-1,1})Beam(7,A+Up*Side*1.02,A+Dir*(Pos(U,1,0)-Pos(U,0,0))*.93,.28,.28,RGB(0xff8408),5);
                }
            }
        }
        for(auto G:Gates)if(G.X>=Block&&G.X<Block+300){
            Strip(3,G.X-11,G.X+11,G.Y,G.Y,.13,6.,Ink);
            for(int I=-8;I<=7;I+=5)for(int Sign:{-1,1})
                Beam(7,Pos(G.X+I,G.Y+5.*Sign,.21),Pos(G.X+I+3,G.Y,.21),.34,.34,RGB(0x1eeaff),5);
        }
        for(auto G:Pillars)if(G.X>=Block&&G.X<Block+300){
            auto A=Pos(G.X,G.Y,0);
            Beam(3,A-Up,A+Up*10,3.,2.,Ink,18);
            Beam(3,A+Up*10.,A+Up*10.55,2.22,2.11,Steel,16);
            Beam(6,A+Up*10.56,A+Up*10.83,1.46,1.46,RGB(0xff4108),12);
            for(int J=0;J<12;J++){
                auto D=FVector(cos(Tau*J/12.),sin(Tau*J/12.),0.);
                Beam(3,A+D*3.,A+D*2.+Up*10.,.146,.124,Steel,5);
            }
            for(int I=1;I<9;I+=3)Beam(6,A+Up*I,A+Up*(I+.58),3.1-.1*I,3.1-.1*I,RGB(0xff4611),20);
        }
        for(double J:V.Jump)if(J>=Block&&J<Block+300){
            for(int I=0;I<6;I++){
                double S=J-30.+I*5.,T=S+5.,H=.1+.24*I;
                B[3].Face(Pos(S,-Edge(S),H),Pos(T,-Edge(T),H+.24),Pos(T,Edge(T),H+.24),Pos(S,Edge(S),H),Steel);
                if(I%2)Strip(6,T-1.1,T,0,0,H+.29,Edge(T),RGB(0xffa013));
            }
        }
        // The road, tunnel and gallery fixtures can cull independently of the skyline.
        Upload(true,1400.f);
        double SiteS=Block+186.;
        int SiteSide=0;
        if(Block>=300&&Block<=5400&&(Block==300||Block==5400||(Block/300)%3==0)&&
            !Bore(SiteS)&&!Bore(SiteS-65.)&&!Bore(SiteS+65.)&&ForkRatio(SiteS)<.01){
            int Preferred=(Block/300+Route)%2?1:-1;
            for(int Dir:{Preferred,-Preferred})if(Clear(Pos(SiteS,Dir*(Edge(SiteS)+43.),0.),34.)){
                SiteSide=Dir;break;
            }
        }
#include "Landmarks.inl"
#include "Stadium.inl"
#include "Places.inl"
        Upload(true,0);
    }
    UE_LOG(LogTemp,Display,TEXT("Built %s, %d environment triangles in %.2f s"),V.Name,FaceCount,FPlatformTime::Seconds()-StartTime);
}
