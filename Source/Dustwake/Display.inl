// Graphics settings belong to this PC, separately from the player's career.
static const int VideoWidths[]={1280,1600,1920,2560,0};
static const int RenderPercents[]={60,75,85,100};
static const int FrameRates[]={0,30,60,90,120,144};
static const TCHAR* DetailNames[]={TEXT("Performance"),TEXT("Balanced"),TEXT("High")};
static FString DisplayFile(bool QA){return FPaths::ProjectSavedDir()/(QA?TEXT("DisplayTest.ini"):TEXT("Display.ini"));}
void ADustHUD::ReadVideo(){
    FString Config;
    if(!FFileHelper::LoadFileToString(Config,*DisplayFile(Demo||Test))){
        // A packaged game otherwise inherits the whole desktop on the first launch.
        if(!Demo&&!Test&&!FParse::Param(FCommandLine::Get(),TEXT("windowed"))&&
            !FParse::Param(FCommandLine::Get(),TEXT("fullscreen"))){
            Pending=FVideo();
            ApplyVideo(false);
        }
        return;
    }
    int Values[5]={};
    const TCHAR* Fields[]={TEXT("Window="),TEXT("Scale="),TEXT("FPS="),TEXT("Sync="),TEXT("Detail=")};
    int Limits[]={5,4,6,2,3};
    for(int I=0;I<5;I++)if(!FParse::Value(*Config,Fields[I],Values[I])||uint32(Values[I])>=uint32(Limits[I]))return;
    Pending={Values[0],Values[1],Values[2],Values[3],Values[4]};
    ApplyVideo(false);
}
bool ADustHUD::ApplyVideo(bool Write){
    if(Write){
        auto Config=FString::Printf(TEXT("[Display]\nWindow=%d\nScale=%d\nFPS=%d\nSync=%d\nDetail=%d\n"),Pending.Size,Pending.Scale,Pending.FPS,Pending.Sync,Pending.Detail);
        if(!FFileHelper::SaveStringToFile(Config,*DisplayFile(Demo||Test)))return false;
    }
    if(!Test){
        auto Set=[](const TCHAR* Key,int Value){
            if(auto* Setting=IConsoleManager::Get().FindConsoleVariable(Key))Setting->Set(Value,ECVF_SetByGameOverride);
        };
        int D=Pending.Detail;
        Set(TEXT("r.ScreenPercentage"),RenderPercents[Pending.Scale]);
        Set(TEXT("r.Shadow.MaxCSMResolution"),512<<D);
        Set(TEXT("r.Shadow.CSM.MaxCascades"),2+D);
        Set(TEXT("r.VolumetricFog.GridPixelSize"),D==2?8:D?12:16);
        Set(TEXT("r.VolumetricFog.GridSizeZ"),D==2?128:D?80:48);
        Set(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"),D==2?96:D?64:32);
        Set(TEXT("r.Lumen.DiffuseIndirect.Allow"),D>0?1:0);
        Set(TEXT("r.Lumen.Reflections.Allow"),D==2?1:0);
        Set(TEXT("r.SSR.Quality"),D==0?1:3);
        Set(TEXT("r.VSync"),Pending.Sync);Set(TEXT("t.MaxFPS"),FrameRates[Pending.FPS]);
        if(!Demo){
            int X=VideoWidths[Pending.Size];
            FIntPoint Desktop=GEngine->GetGameUserSettings()->GetDesktopResolution();
            bool Borderless=!X||(Desktop.X>0&&(X>Desktop.X||X*9/16>Desktop.Y));
            if(Borderless)Pending.Size=4;
            UGameUserSettings::RequestResolutionChange(Borderless?Desktop.X:X,Borderless?Desktop.Y:X*9/16,
                Borderless?EWindowMode::WindowedFullscreen:EWindowMode::Windowed,false);
        }
    }
    Video=Pending;return true;
}
