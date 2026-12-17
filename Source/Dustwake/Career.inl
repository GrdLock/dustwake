static FString CareerPath(bool QA){return FPaths::ProjectSavedDir()/(QA?TEXT("SeasonTest.dw"):TEXT("Season.dw"));}
bool ADustHUD::LoadRecord(const FString& PathName,FCareer& Record) const {
    static_assert(sizeof(FCareer)==392,"Migrate existing player records before changing format");
    if(IFileManager::Get().FileSize(*PathName)!=sizeof(FCareer)+4)return false;
    TArray<uint8> Bytes;
    if(!FFileHelper::LoadFileToArray(Bytes,*PathName)||Bytes.Num()!=sizeof(FCareer)+4)return false;
    uint32 Check=0;
    FMemory::Memcpy(&Check,Bytes.GetData()+sizeof(FCareer),4);
    if(FCrc::MemCrc32(Bytes.GetData(),sizeof(FCareer))!=Check)return false;
    FCareer Data;
    FMemory::Memcpy(&Data,Bytes.GetData(),sizeof(Data));
    if(Data.Version!=FCareer{}.Version||uint32(Data.Craft)>=6||uint32(Data.Next)>10||uint32(Data.Level)>2)return false;
    if(Data.Season<1||Data.Credits<0||Data.Cups<0||Data.Wins<0||uint32(Data.Blur)>1||uint32(Data.Bumps)>1)return false;
    for(int Vol:Data.Volume)if(uint32(Vol)>10)return false;
    uint64 Used=0;
    for(int K:Data.Keys){
        if(uint32(K)>=UE_ARRAY_COUNT(Bindings)||(Used&(1ull<<K)))return false;
        Used|=1ull<<K;
    }
    for(int I=0;I<6;I++){
        if(uint32(Data.Paint[I])>=8||uint32(Data.Stripe[I])>=8||uint32(Data.Points[I])>120)return false;
        for(int Tier:Data.Mods[I])if(uint32(Tier)>3)return false;
    }
    for(int Medal:Data.Medals)if(uint32(Medal)>3)return false;
    for(int Pos:Data.Results)if(uint32(Pos)>6)return false;
    for(double T:Data.Times)if(!FMath::IsFinite(T)||T<0||T>2.e7)return false;
    Record=Data;return true;
}
void ADustHUD::SaveProfile(){
    FString File=CareerPath(Demo||Test);
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(&Save),sizeof(Save));
    uint32 Check=FCrc::MemCrc32(Bytes.GetData(),Bytes.Num());
    Bytes.Append(reinterpret_cast<const uint8*>(&Check),4);
    auto& Files=IFileManager::Get();
    FString Temp=File+TEXT(".tmp");
    SaveError=true;
    if(!FFileHelper::SaveArrayToFile(Bytes,*Temp))return;
    TArray<uint8> Verify;
    if(!FFileHelper::LoadFileToArray(Verify,*Temp)||Verify!=Bytes)return;
    FCareer Previous;
    if(LoadRecord(File,Previous)&&!Files.Move(*(File+TEXT(".bak")),*File,true))return;
    SaveError=!Files.Move(*File,*Temp,true);
}
void ADustHUD::ReadProfile(){
    FString File=CareerPath(Demo||Test);
    Save=FCareer();
    for(FString Src:{File,File+TEXT(".tmp"),File+TEXT(".bak")}){
        if(!LoadRecord(Src,Save))continue;
        if(Src!=File){
            if(Src.EndsWith(TEXT(".tmp")))IFileManager::Get().Move(*File,*Src,true);
            else SaveProfile();
            NotifyPlayer(TEXT("Restored progress from backup"));
        }
        return;
    }
    FString Legacy;
    if(!Demo&&!Test&&FFileHelper::LoadFileToString(Legacy,*(FPaths::ProjectSavedDir()/TEXT("CalderaBest.txt"))))Save.Times[0]=FCString::Atod(*Legacy);
}
void ADustHUD::ApplyCraft(){
    auto Switch=[&](int Id){
        if(!Id)return;
        Swap(Runs[0].Body,Runs[Id].Body);
        for(int J=0;J<2;J++){
            Swap(Runs[0].Flame[J],Runs[Id].Flame[J]);
            if(Corona.Num()==12)Swap(Corona[J],Corona[2*Id+J]);
        }
    };
    Switch(Installed);Installed=Save.Craft;Switch(Installed);
    auto* Model=CastChecked<UProceduralMeshComponent>(Runs[0].Body);
    int Id=Installed,Section=PanelIndex[Id];
    if(BodyColors[Id].IsEmpty())return;
    auto PartCopy=*Model->GetProcMeshSection(Section);
    for(int J=0;J<PartCopy.ProcVertexBuffer.Num();J++){
        FColor C=BodyColors[Id][J];
        double R=C.R,G=C.G,B=C.B;
        bool Main=Id==0?R>2*G:Id==1?G>R*2:Id==2?B>R:Id==3?G>R*.68:Id==4?R>G*.12:G>R*.17&&B<R*.17;
        int Index=Main?Save.Paint[Id]:Save.Stripe[Id];
        if(Index)C=(RGB(Swatch[Index])*float(.82+.18*FMath::Max3(R,G,B)/255.)).ToFColor(false);
        PartCopy.ProcVertexBuffer[J].Color=C;
    }
    Model->SetProcMeshSection(Section,PartCopy);
}
void ADustHUD::Panel(EPanel Which,int Item){
    Page=Which;Row=Item;Buttons.Reset();Rebind=-1;NoticeUntil=0;
}
void ADustHUD::NotifyPlayer(FString Msg){Notice=Msg;NoticeUntil=FPlatformTime::Seconds()+2.;}
void ADustHUD::Launch(int Id,bool IsSeries){
    Series=IsSeries;
    QueuedTrack=IsSeries?Save.Next%10:Id;
    IntroFrame=0;IntroStart=FPlatformTime::Seconds();
    Buttons.Reset();
}
void ADustHUD::BeginEvent(){
    int Id=QueuedTrack;
    QueuedTrack=-1;
    bool IsSeries=Series;
    if(IsSeries&&Save.Next==10){
        Save.Next=0;Save.Season++;
        for(int& V:Save.Points)V=0;
        for(int& V:Save.Results)V=0;
        SaveProfile();
    }
    LoadCourse(IsSeries?Save.Next:Id);Difficulty=Save.Level;
    Best=Save.Times[Route];Reward=0;SeriesRank=0;PB=false;
    Panel(Home);ResetRace();MoveScene(.016);
}
int ADustHUD::Rank(int Id)const{
    int Pos=1;
    for(int I=0;I<6;I++)
        if(Save.Points[I]>Save.Points[Id]||(Save.Points[I]==Save.Points[Id]&&I<Id))Pos++;
    return Pos;
}
void ADustHUD::Award(){
    int Payout[]={900,600,420,280,200,160};
    Reward=Payout[Place-1]+Difficulty*50;
    PB=!Best||Timer<Best;
    if(PB)Best=Save.Times[Route]=Timer;
    if(Place==1)Save.Wins++;
    Save.Medals[Route]=FMath::Max(Save.Medals[Route],4-Place);
    if(Series&&Save.Next==Route){
        Save.Results[Route]=Place;
        // Freeze the remaining field at the player's finish line crossing.
        for(int I=0;I<6;I++){
            int Ahead=0;
            for(int J=0;J<6;J++)if(I!=J){
                double A=Runs[J].End?-Runs[J].End:Runs[J].S-100000.;
                double D=Runs[I].End?-Runs[I].End:Runs[I].S-100000.;
                if(A>D||(A==D&&J<I))Ahead++;
            }
            Save.Points[I]+=ScoreTable[Ahead];
        }
        Save.Next++;SeriesRank=Rank(0);
        if(Save.Next==10&&SeriesRank==1){Save.Cups++;Reward+=2000;}
    }
    Save.Credits+=Reward;SaveProfile();SetPhase(4);Panel(FinishPanel);
}
void ADustHUD::Choose(int D){
    int StepDir=D?D:1;
    auto BackHome=[&](){ResetRace();SetPhase(0);Panel(Home);MoveScene(.016);};
    auto VisitGarage=[&](){ParentPage=Page;ReturnRow=Row;Panel(Garage);};
    if(Page==Garage&&Row<6){
        int Id=Save.Craft;
        if(Row==0)Save.Craft=(Id+StepDir+6)%6;
        else if(Row<3){
            int& Palette=Row==1?Save.Paint[Id]:Save.Stripe[Id];
            Palette=(Palette+StepDir+8)%8;
        }else{
            if(D)return;
            int& Tier=Save.Mods[Id][Row-3];int Cost=300*(Tier+1);
            if(Tier>=3){NotifyPlayer(TEXT("Already at maximum level"));return;}
            if(Save.Credits<Cost){NotifyPlayer(FString::Printf(TEXT("Earn %d more credits to install"),Cost-Save.Credits));return;}
            Save.Credits-=Cost;Tier++;NotifyPlayer(TEXT("Upgrade installed"));
        }
        ApplyCraft();SaveProfile();return;
    }
    if(Page==Options&&Row<6){
        if(!Row)Save.Level=(Save.Level+StepDir+3)%3;
        else if(Row<=3){
            int& Level=Save.Volume[Row-1];Level=D?FMath::Clamp(Level+D,0,10):(Level+1)%11;
        }else if(Row==4)Save.Blur^=1;
        else Save.Bumps^=1;
        SaveProfile();return;
    }
    if(Page==DisplayPanel&&Row<5){
        int* Items[]={&Pending.Size,&Pending.Scale,&Pending.Detail,&Pending.FPS,&Pending.Sync};
        int Limits[]={5,4,3,6,2};
        *Items[Row]=(*Items[Row]+StepDir+Limits[Row])%Limits[Row];
        return;
    }
    if(D)return;
    switch(Page){
        case Home:
            if(!Row)Panel(League);
            else if(Row==1)Panel(Select,Picked);
            else if(Row==2)VisitGarage();
            else if(Row==3)Panel(Honours);
            else if(Row==4)Panel(Options);
            else {SaveProfile();PlayerOwner->ConsoleCommand(TEXT("quit"));}
            break;
        case League:
            if(!Row)Launch(0,true);
            else if(Row==1)VisitGarage();
            else Panel(Home);
            break;
        case Select:
            if(Row<10){Picked=Row;Launch(Row,false);}
            else if(Row==10)VisitGarage();
            else Panel(Home,1);
            break;
        case Garage:Panel(ParentPage,ReturnRow);break;
        case Honours:Panel(Home,3);break;
        case Options:
            if(Row==6)Panel(Controls);
            else if(Row==7){
                Pending=Video;
                // Alt+Enter can change the window independently of the saved preset.
                if(!Demo&&!Test&&GEngine->GameViewport&&GEngine->GameViewport->Viewport){
                    auto* View=GEngine->GameViewport->Viewport;
                    if(View->GetWindowMode()!=EWindowMode::Windowed)Pending.Size=4;
                    else for(int I=0;I<4;I++)
                        if(View->GetSizeXY()==FIntPoint(VideoWidths[I],VideoWidths[I]*9/16))Pending.Size=I;
                }
                Panel(DisplayPanel);
            }
            else if(State==3)Panel(Pause,2);else Panel(Home,4);
            break;
        case DisplayPanel:
            if(Row==5)NotifyPlayer(ApplyVideo(true)?TEXT("Display settings saved"):TEXT("Unable to save display settings"));
            else if(Row==6)Pending=FVideo();
            else Panel(Options,7);
            break;
        case Controls:
            if(Row<9)Rebind=Row;
            else if(Row==9){for(int I=0;I<9;I++)Save.Keys[I]=I;SaveProfile();NotifyPlayer(TEXT("Default keys restored"));}
            else Panel(Options,6);
            break;
        case Pause:
            if(!Row)SetPhase(LastState);
            else if(Row==1){Difficulty=Save.Level;ResetRace();}
            else if(Row==2)Panel(Options);
            else BackHome();
            break;
        case FinishPanel:
            if(!Row){
                if(Series){BackHome();Panel(League);}
                else Launch(Route,false);
            }else if(Row==1){BackHome();Panel(Series?League:Select,Series?1:Picked);VisitGarage();}
            else BackHome();
            break;
    }
}
void ADustHUD::Navigate(){
    auto Tap=[&](FKey K){return PlayerOwner->WasInputKeyJustPressed(K);};
    auto Bound=[&](int Action){return Tap(KeyFor(Save.Keys[Action]));};
    bool Back=Tap(EKeys::Escape)||Tap(EKeys::BackSpace)||Tap(EKeys::Gamepad_FaceButton_Right);
    bool Start=Tap(EKeys::Gamepad_Special_Right);
    if(Rebind>=0){
        if(Back){Rebind=-1;return;}
        for(int I=0;I<int(UE_ARRAY_COUNT(Bindings));I++)if(Tap(KeyFor(I))){
            for(int J=0;J<9;J++)if(Save.Keys[J]==I)Save.Keys[J]=Save.Keys[Rebind];
            Save.Keys[Rebind]=I;Rebind=-1;SaveProfile();NotifyPlayer(TEXT("Binding saved"));return;
        }
        return;
    }
    if(Bound(7))Silent=!Silent;
    if(Bound(8))Mix->Music=!Mix->Music;
    if(State==1||State==2){
        if(Back||Start||Bound(6)){LastState=State;SetPhase(3);Panel(Pause);}
        else if(Bound(5)){Difficulty=Save.Level;ResetRace();}
        return;
    }
    if(Page==Select&&Row<10)Picked=Row;
    if(Page==Pause&&(Start||Bound(6))){SetPhase(LastState);return;}
    if(Back){
        switch(Page){
            case Home:break;
            case Pause:SetPhase(LastState);break;
            case FinishPanel:Row=2;Choose(0);break;
            case Garage:Panel(ParentPage,ReturnRow);break;
            case Options:Row=8;Choose(0);break;
            case DisplayPanel:Panel(Options,7);break;
            case Controls:Panel(Options,6);break;
            default:Panel(Home,Page==Select?1:Page==Honours?3:0);break;
        }
        return;
    }
    int Count=Buttons.Num();if(!Count)return;
    float X=0,Y=0;
    if(PlayerOwner->GetMousePosition(X,Y)){
        bool Click=Tap(EKeys::LeftMouseButton);
        FVector2D Mouse(X,Y);
        if(Click||!Pointer.Equals(Mouse,.25)){
            Pointer=Mouse;
            for(int I=0;I<Count;I++)if(Buttons[I].IsInside(Mouse)){
                Row=I;
                if(Click){Choose(((Page==Garage&&Row<3)||(Page==Options&&Row<6)||(Page==DisplayPanel&&Row<5))&&X<Buttons[I].GetCenter().X?-1:0);return;}
            }
        }
    }
    if(Tap(EKeys::Up)||Tap(EKeys::Gamepad_DPad_Up))Row=(Row+Count-1)%Count;
    if(Tap(EKeys::Down)||Tap(EKeys::Gamepad_DPad_Down))Row=(Row+1)%Count;
    if(Tap(EKeys::Left)||Tap(EKeys::Gamepad_DPad_Left))Choose(-1);
    else if(Tap(EKeys::Right)||Tap(EKeys::Gamepad_DPad_Right))Choose(1);
    else if(Tap(EKeys::Enter)||Tap(EKeys::Gamepad_FaceButton_Bottom))Choose(0);
}
void ADustHUD::CheckRun(){
    CaptureView=false;
    auto Shot=[&](FString Name){
        FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Screenshots")/(TEXT("Series")+Name+TEXT(".png"))),false,false);
    };
    QAFrame++;
    if(QAFrame==1){
        UE_LOG(LogTemp,Display,TEXT("QA boot: season %d round %d craft %d drive %d"),Save.Season,Save.Next,Save.Craft,Save.Mods[Save.Craft][0]);
        Save=FCareer();Save.Level=1;ApplyCraft();SaveProfile();
    }
    if(QAFrame==25)Shot(TEXT("Home"));
    if(QAFrame==30){Row=2;Choose(0);Choose(1);Row=1;Choose(1);Row=2;Choose(-1);}
    if(QAFrame==43)Shot(TEXT("Garage"));
    if(QAFrame==46)Panel(Select,4);
    if(QAFrame==50)Shot(TEXT("Pick"));
    if(QAFrame==53)Panel(Options);
    if(QAFrame==56)Shot(TEXT("Options"));
    if(QAFrame==57){Row=7;Choose(0);Pending=FVideo();Choose(1);Row=1;Choose(-1);Row=5;Choose(0);Video=FVideo();ReadVideo();
        UE_LOG(LogTemp,Display,TEXT("QA display restore %d %d"),Video.Size,Video.Scale);}
    if(QAFrame==58)Shot(TEXT("Display"));
    if(QAFrame==59){Pending=FVideo();Pending.Detail=1;Pending.Scale=2;ApplyVideo(true);Panel(Controls);}
    if(QAFrame==60)Shot(TEXT("Controls"));
    if(QAFrame==62)Panel(League);
    if(QAFrame==63)Shot(TEXT("Circuit"));
    if(QAFrame==66)Choose(0);
    if(State==2){
        double D=Runs[0].S;
        if(Series&&Lap==3&&Route==1&&Runs[0].Previous<L*2.){
            Runs[0].Previous=D;Shot(TEXT("LapTime"));
        }
        if(Route&&Lap==2&&D>L+Tour[Route].Fork+170.&&D<L+Tour[Route].Fork+510.&&Runs[0].Previous<0){
            Runs[0].Previous=D;
            UE_LOG(LogTemp,Display,TEXT("QA open lane %d at %.2f"),Route,Runs[0].X);
            Shot(FString::Printf(TEXT("%dOpen"),Route));
        }
        if(FrameIndex>6)return;
        double Points[]={6.,254.,Tour[Route].Bore[0][0]+34.,Route?Tour[Route].Fork-215.:2500.,Route?Tour[Route].Fork+161.:2800.,Tour[Route].Bore[1][0]+40.,5480.};
        static const TCHAR* Angles[]={TEXT("Start"),TEXT("Grid"),TEXT("Tunnel"),TEXT("Vista"),TEXT("Fork"),TEXT("Depth"),TEXT("Final")};
        if(D>Points[FrameIndex]){
            EndClock++;
            if(Series&&FrameIndex==1&&EndClock==8){
                CaptureView=true;Shot(FString::Printf(TEXT("%dCard"),Route));
            }
            if(EndClock==10){
                Shot(FString::Printf(TEXT("%d%s"),Route,Angles[FrameIndex]));
                EndClock=0;FrameIndex++;
            }
        }
    }
    if(State!=4)return;
    EndClock++;
    if(EndClock==3)Shot(FString::Printf(TEXT("%dFinish"),Route));
    if(EndClock!=5)return;
    FrameIndex=0;EndClock=0;
    UE_LOG(LogTemp,Display,TEXT("QA completed %d in %.2fs / rank %d / credits %d / saved %d / score %d"),Route,Timer,Place,Save.Credits,!SaveError,Save.Points[0]);
    if(!Series){
        UE_LOG(LogTemp,Display,TEXT("QA single complete: craft %d drive %d round %d"),Installed,Save.Mods[Installed][0],Save.Next);
        PlayerOwner->ConsoleCommand(TEXT("quit"));return;
    }
    if(Save.Next==10){
        int Money=Save.Credits;
        ReadProfile();ApplyCraft();
        UE_LOG(LogTemp,Display,TEXT("QA reload %d, credits %d matching %d, drive %d"),Save.Next,Save.Credits,Save.Credits==Money,Save.Mods[Save.Craft][0]);
        UE_LOG(LogTemp,Display,TEXT("QA trophies: cups %d wins %d"),Save.Cups,Save.Wins);
        SaveProfile();
        FString TestFile=CareerPath(true);
        if(Demo&&!SaveError&&FFileHelper::SaveStringToFile(TEXT("corrupt test record"),*TestFile)){
            ReadProfile();FCareer Backup;
            UE_LOG(LogTemp,Display,TEXT("QA save recovery %d"),Save.Next==10&&Save.Credits==Money&&LoadRecord(TestFile,Backup)&&LoadRecord(TestFile+TEXT(".bak"),Backup));
        }
        Panel(Select,3);Choose(0);return;
    }
    if(Save.Next==3){Row=1;Choose(0);Row=3;Choose(0);Row=6;Choose(0);ReadProfile();}
    else Choose(0);
    Row=0;Choose(0);
}
