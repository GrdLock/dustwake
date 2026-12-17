#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Race.generated.h"

UCLASS()
class ADustGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ADustGameMode();
};

struct FPilotRun
{
    double S=0, X=0, VX=0, V=0, Bank=0, Yaw=0, Lift=0, VZ=0, Hit=0, Jet=0, End=0;
    double Charge=1,PadTime=0,Previous=-100; bool Burning=false; UActorComponent* Body=nullptr;
    UActorComponent* Flame[2]={};
};

UCLASS()
class ADustHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void DrawHUD() override;
private:
    struct FCareer {
        uint32 Version=0x44573102;
        int32 Next=0,Points[6]={},Wins=0,Cups=0,Credits=0,Season=1;
        int32 Craft=0,Paint[6]={},Stripe[6]={},Mods[6][3]={},Medals[10]={},Results[10]={};
        int32 Level=1,Volume[3]={8,7,9},Blur=1,Bumps=1,Keys[9]={0,1,2,3,4,5,6,7,8};
        double Times[10]={};
    } Save;
    enum EPanel {Home,League,Select,Garage,Honours,Options,Controls,DisplayPanel,Pause,FinishPanel};
    bool LoadRecord(const FString& PathName,FCareer& Record) const;
    struct FVideo { int Size=1,Scale=3,FPS=0,Sync=0,Detail=2; };
    FVideo Video,Pending;
    bool ApplyVideo(bool Write);
    void ReadVideo();
    EPanel Page=Home,ParentPage=Home;
    int Row=0,ReturnRow=0,Rebind=-1,Installed=0,Reward=0,SeriesRank=0,Picked=0,QAFrame=0;
    bool Series=false,PB=false,SaveError=false;
    FVector2D Pointer=FVector2D(-1,-1);
    TArray<FBox2D> Buttons;
    FString Notice;
    double NoticeUntil=0;
    void Panel(EPanel Which,int Item=0);
    void Navigate();
    void Choose(int Direction);
    void ApplyCraft();
    void SaveProfile();
    void ReadProfile();
    void Launch(int Id,bool IsSeries);
    void BeginEvent();
    int QueuedTrack=-1,IntroFrame=0;
    double IntroStart=0;
    void Award();
    void LoadCourse(int Id);
    void GenerateRoute();
    void CheckRun();
    void NotifyPlayer(FString Msg);
    int Rank(int Id) const;
    TArray<FVector> HomePath,HomeGates,HomePillars;
    TArray<class UProceduralMeshComponent*> HomeMesh,CourseMesh;
    class UMaterialInterface* Surfaces[9]={};
    class UDirectionalLightComponent* KeyLight=nullptr;
    class UExponentialHeightFogComponent* Fog=nullptr;
    struct FRotatingDetail {
        USceneComponent* Object;
        FQuat Frame;
        double Velocity;
    };
    TArray<FRotatingDetail> Rotors;
    int PanelIndex[6]={};
    TArray<FColor> BodyColors[6];
    void LoadCircuit();
    void Sky();
    void ResetRace();
    void Step(double Dt);
    void MoveScene(double Dt);
    void SetPhase(int Phase);
    FPilotRun Runs[6];
    TArray<FVector> Path;
    TArray<FVector> Gates, Pillars;
    TArray<USceneComponent*> Dust,Corona,Drift;
    double DustBudget[6]={};
    TArray<float> DustWidth,DustSpin;
    TArray<FVector> DustVelocity;
    TArray<double> DustLife;
    AActor* Stage=nullptr;
    class ACameraActor* Camera=nullptr;
    class UAudioComponent* Motor=nullptr;
    TMap<int32,TStrongObjectPtr<class UFont>> Typefaces;
    TSharedPtr<struct FTrackAudio> Mix;
    class UPointLightComponent* Fire[2]={};
    class UPointLightComponent* MarkerLights[4]={};
    class UPointLightComponent* Lamps[10]={};
    int State=0, LastState=0, Place=6, Lap=1, Particle=0;
    double Elapsed=0, Timer=0, Remaining=0, Energy=1, Lock=0, Pad=0, LastPad=-100, Shake=0, SmoothX=0, Roll=0, SmoothedJet=0, Best=0;
    double Splits[3]={};
    bool Demo=false;
    int Difficulty=1, FrameIndex=0;
    double EndClock=0,ProbeStart=0,ProbeLast=0;
    TArray<double> FrameDurations;
    TStrongObjectPtr<class UTexture2D> Postcards[10];
    int ProbeFrames=0;
    bool CaptureView=false,MeasureLaps=false,SampleDone=false;
    bool Silent=false, Ready=false, Test=false;
    FVector At(double S,double X=0,double Z=0) const;
    FRotator Facing(double S,double X=0) const;
};
