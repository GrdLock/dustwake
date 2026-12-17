    if(State==0||State>=3){
        Buttons.Reset();
        float OX=(W-1600*S)*.5f,OY=(H-900*S)*.5f;
        FLinearColor Ash(.55f,.68f,.76f),Base(.005f,.012f,.024f,.93f),Amber(1,.67f,.14f);
        auto Box=[&](float X,float Y,float A,float B,FLinearColor Fill){DrawRect(Fill,OX+X*S,OY+Y*S,A*S,B*S);};
        auto Text=[&](FString Str,float X,float Y,float Size,FLinearColor Tint,bool Mid=false){Label(Str,OX+X*S,OY+Y*S,Size,Tint,Mid);};
        auto Line=[&](float X,float Y,float A,float B,FLinearColor Tint,float Width=2){DrawLine(OX+X*S,OY+Y*S,OX+A*S,OY+B*S,Tint,Width*S);};
        auto Button=[&](float Y,FString Title,FString Value=TEXT(""),float Height=59.f,float Size=26.f,float Width=578.f){
            int I=Buttons.Num();bool Active=Row==I;
            float X=85.f;
            Buttons.Emplace(FVector2D(OX+X*S,OY+Y*S),FVector2D(OX+(X+Width)*S,OY+(Y+Height)*S));
            Box(X,Y,Width,Height,Active?FLinearColor(.89f,.098f,.019f,.96f):FLinearColor(.01f,.027f,.046f,.86f));
            if(Active)Box(X,Y,5,Height,Milk);
            Text(Title,X+23,Y+(Height-Size)*.48f,Size,Milk);
            if(!Value.IsEmpty())Text(Value,X+Width-122,Y+(Height-20)*.43f,20,Active?Milk:Cyan,true);
            else if(Active)Text(TEXT(">>"),X+Width-51,Y+(Height-23)*.4f,22,Milk);
        };
        auto Tag=[&](FString Loc){Text(Loc,87,77,19,Cyan);};
        auto Title=[&](FString Str){Text(Str,82,108,64,Milk);};
        auto Frame=[&](FString Head){
            Box(770,182,738,588,Base);Box(770,182,738,4,Orange);
            Text(Head,809,211,23,Cyan);
        };
        auto Stats=[&](){
            int C=Save.Craft;
            Box(869,640,637,136,Base);Box(869,640,6,136,Orange);
            Text(FString(CraftNames[C]).ToUpper(),899,650,40,Milk);
            double StatsValue[]={122.+PaceBonus[C]+Save.Mods[C][0]*2.,39.+TurnBonus[C]+Save.Mods[C][1]*2.,160.+JetBonus[C]+Save.Mods[C][2]*2.};
            for(int I=0;I<3;I++){
                float X=901+I*201;
                Text(I==0?TEXT("CRUISE"):I==1?TEXT("STEERING"):TEXT("BOOST"),X,705,16,Ash);
                Text(FString::FromInt(int(FMath::RoundToInt(StatsValue[I]*(I==1?2.:2.2369363))))+(I==1?TEXT(" / 100"):TEXT(" MPH")),X,728,23,Cyan);
            }
        };
        auto Standings=[&](){
            Frame(FString::Printf(TEXT("CIRCUIT   /   SEASON %02d      +      %d OF 10 COMPLETE"),Save.Season,Save.Next));
            for(int I=0;I<6;I++){
                int PlaceId=Rank(I);float Y=221+PlaceId*58;
                if(!I)Box(799,Y-6,673,49,FLinearColor(.03f,.16f,.18f,.72f));
                Text(FString::Printf(TEXT("%02d"),PlaceId),821,Y,25,Ash);
                Text(Pilots[I],901,Y,28,I?Milk:Cyan);
                Text(FString::Printf(TEXT("%d  PTS"),Save.Points[I]),1376,Y,25,I?Milk:Cyan,true);
            }
            for(int I=0;I<10;I++){
                int R=Save.Results[I];float X=814+I*65;
                Box(X,652,56,52,R==1?Amber:R?FLinearColor(.17f,.32f,.41f):FLinearColor(.032f,.069f,.102f));
                Text(R?FString::Printf(TEXT("P%d"),R):FString::Printf(TEXT("%02d"),I+1),X+28,666,20,R==1?Base:Milk,true);
            }
            Text(TEXT("POINTS PER FINISH     12   /   9   /   7   /   5   /   3   /   1"),812,725,17,Ash);
        };
        if(QueuedTrack>=0){
            const auto& Event=Tour[QueuedTrack];
            if(Postcards[QueuedTrack].IsValid()){
                float Fill=FMath::Max(W/1600.f,H/900.f);
                DrawTexture(Postcards[QueuedTrack].Get(),(W-1600*Fill)*.5f,(H-900*Fill)*.5f,1600*Fill,900*Fill,0,0,1,1,FLinearColor::White,BLEND_Opaque);
            }
            Shade(false,W*.87f,.91f);Shade(true,H*.35f,.6f);Shade(true,H*.59f,.98f,true);
            DrawRect(FLinearColor(.003f,.009f,.021f,.14f),0,0,W,H);
            Box(87,91,73,6,Orange);
            Text(Series?FString::Printf(TEXT("WORLD SERIES     /     ROUND %02d OF 10"),QueuedTrack+1):TEXT("SINGLE RACE"),87,116,26,Cyan);
            Text(Event.Region,88,480,25,Cyan);
            Text(FString(Event.Name).ToUpper(),80,518,89,Milk);
            Text(Event.Feature,89,637,27,Milk);
            Line(89,722,1510,722,FLinearColor(.68f,.79f,.91f,.65f),1.5f);
            Text(TEXT("VEHICLE"),90,757,17,Ash);
            Text(CraftNames[Save.Craft],90,784,29,Milk);
            Text(TEXT("RACE DISTANCE"),497,757,17,Ash);
            Text(TEXT("3 LAPS    /    11.18 MI"),497,784,29,Milk);
            Text(TEXT("PERSONAL BEST"),941,757,17,Ash);
            Text(Save.Times[QueuedTrack]?Clock(Save.Times[QueuedTrack]):TEXT("--:--.--"),941,784,29,Milk);
            Text(TEXT("STARTING GRID"),1312,757,17,Ash);
            for(int I=0;I<5;I++)Box(1315+I*36,793,26,13,I<=int((FPlatformTime::Seconds()-IntroStart)*6)?Orange:FLinearColor(.18f,.24f,.28f));
            return;
        }
        Shade(false,W*.83f,.98f);Shade(true,H*.24f,.77f);Shade(true,H*.21f,.95f,true);
        if(State>2)DrawRect(FLinearColor(.001f,.006f,.013f,.57f),0,0,W,H);
        for(int I=0;I<3;I++)Line(92+I*12,54,102+I*12,34,I==2?Milk:Orange,7);
        Text(TEXT("D U S T W A K E      /      R A C I N G"),148,34,16,Milk);
        Box(1151,31,355,42,Dark);
        Text(FString::Printf(TEXT("%d   CR"),Save.Credits),1245,40,21,Amber,true);
        Text(FString::Printf(TEXT("%d   CUPS"),Save.Cups),1413,40,21,Milk,true);
        Line(85,816,1506,816,FLinearColor(.55f,.71f,.86f,.4f),1);
        Text(Rebind>=0?TEXT("PRESS A NEW KEY      /      ESC TO CANCEL"):TEXT("UP / DOWN    Navigate          LEFT / RIGHT    Adjust          ENTER    Select          ESC    Back"),86,839,18,Milk);
        if(SaveError)Text(TEXT("SAVE FAILED  /  Check disk access"),1110,838,20,Orange);
        else if(FPlatformTime::Seconds()<NoticeUntil)Text(Notice,1210,837,20,Cyan,true);
        else Text(Silent?TEXT("SOUND MUTED"):!Mix->Music?TEXT("MUSIC OFF"):TEXT("LOCAL CAREER     /     AUTO SAVE"),1343,840,16,Ash,true);
        if(Page==Home){
            Text(TEXT("DUSTWAKE"),72,106,115,Milk);
            Text(TEXT("A N T I G R A V I T Y      /      W O R L D   S E R I E S"),91,237,18,Cyan);
            const TCHAR* Labels[]={TEXT("CIRCUIT"),TEXT("SINGLE RACE"),TEXT("GARAGE"),TEXT("TROPHY ROOM"),TEXT("SETTINGS"),TEXT("EXIT GAME")};
            for(int I=0;I<6;I++)Button(327+I*71,Labels[I],I==0?FString::Printf(TEXT("%02d / 10"),Save.Next):I==2?FString(CraftNames[Save.Craft]):FString(),64,32,540);
            Stats();
        }else if(Page==League){
            Tag(TEXT("01    /    CHAMPIONSHIP"));Title(TEXT("CIRCUIT"));
            int Id=Save.Next%10;
            Text(Save.Next==10?FString::Printf(TEXT("SEASON COMPLETE     /     RANK %d"),Rank(0)):FString::Printf(TEXT("NEXT UP     /     ROUND %02d"),Id+1),88,230,21,Amber);
            Text(FString(Tour[Id].Name).ToUpper(),85,272,49,Milk);
            Text(Tour[Id].Feature,89,344,23,Ash);
            Text(FString::Printf(TEXT("%s     /     3 LAPS     /     11.18 MI"),CraftNames[Save.Craft]),89,394,21,Cyan);
            Button(507,Save.Next==10?TEXT("START NEW SEASON"):Save.Next?TEXT("CONTINUE CIRCUIT"):TEXT("START CIRCUIT"));
            Button(576,TEXT("GARAGE"));Button(645,TEXT("BACK"));
            Standings();
        }else if(Page==Select){
            Tag(TEXT("02    /    EVENT SELECT"));Title(TEXT("SINGLE RACE"));
            int Id=Row<10?Row:Picked;
            auto& V=Tour[Id];
            for(int I=0;I<10;I++)Button(199+I*47,FString::Printf(TEXT("%02d      %s"),I+1,Tour[I].Name),Save.Times[I]?Clock(Save.Times[I]):TEXT("--:--.--"),43,22);
            Button(681,TEXT("GARAGE"),CraftNames[Save.Craft],45,22);Button(732,TEXT("BACK"),TEXT(""),45,22);
            bool Photo=Postcards[Id].IsValid();
            if(Photo){
                Box(770,183,738,593,Base);
                DrawTexture(Postcards[Id].Get(),OX+770*S,OY+183*S,738*S,405*S,0,.012f,1,.976f,FLinearColor::White,BLEND_Opaque);
                Box(770,183,738,5,Orange);
                Box(794,207,227,37,Dark);
                Text(V.Region,807,215,18,Cyan);
                Box(1288,555,195,194,FLinearColor(.013f,.033f,.052f,.96f));
                Box(1288,555,195,3,Cyan);
                Text(FString(V.Name).ToUpper(),801,606,38,Milk);
                Text(V.Feature,804,661,20,Ash);
                for(int J=0;J<5;J++)Box(805+J*19,716,14,15,J<V.Grade?Amber:FLinearColor(.09f,.16f,.21f));
                Text(FString::Printf(TEXT("%d / 5       +       3 LAPS       +       11.18 MI"),V.Grade),913,712,18,Milk);
            }else{
                Frame(V.Region);
                Text(FString(V.Name).ToUpper(),806,248,45,Milk);
            }
            FBox2D Bounds(ForceInit);
            FVector2D Trail[201];Trail[0]=FVector2D::ZeroVector;Bounds+=Trail[0];
            for(int I=1;I<=200;I++){
                double A=Heading(Id,I*30.-15.);
                Trail[I]=Trail[I-1]+FVector2D(sin(A),-cos(A));Bounds+=Trail[I];
            }
            for(auto& P:Trail)P=(P-Bounds.GetCenter())*((Photo?146.:301.)/Bounds.GetSize().GetMax())+(Photo?FVector2D(1385,652):FVector2D(1127,475));
            for(int I=1;I<=200;I++)Line(Trail[I-1].X,Trail[I-1].Y,Trail[I].X,Trail[I].Y,I<30?Orange:Cyan,4);
            Box(Trail[0].X-6,Trail[0].Y-6,12,12,Milk);
            if(!Photo){
                Text(V.Feature,810,659,23,Milk);
                Text(FString::Printf(TEXT("DIFFICULTY   %d / 5        +        3 LAPS        +        11.18 MI"),V.Grade),810,709,19,Ash);
            }
        }else if(Page==Garage){
            Tag(TEXT("03    /    WORKSHOP"));Title(TEXT("GARAGE"));
            int C=Save.Craft;
            Button(208,TEXT("Vehicle"),FString::Printf(TEXT("<  %s  >"),CraftNames[C]));
            Button(274,TEXT("Body paint"),FString::Printf(TEXT("<  %s  >"),Palettes[Save.Paint[C]]));
            Button(340,TEXT("Trim"),FString::Printf(TEXT("<  %s  >"),Palettes[Save.Stripe[C]]));
            Text(TEXT("PERMANENT UPGRADES     /     THIS VEHICLE"),89,435,18,Cyan);
            for(int I=0;I<3;I++){
                int Tier=Save.Mods[C][I];
                Button(479+I*66,FString::Printf(TEXT("%s      %d / 3"),I==0?TEXT("Drive"):I==1?TEXT("Handling"):TEXT("Boost"),Tier),Tier==3?TEXT("MAX"):FString::Printf(TEXT("%d CR"),300*(Tier+1)));
            }
            Button(705,TEXT("DONE"));Stats();
        }else if(Page==Honours){
            Tag(TEXT("04    /    CAREER"));Title(TEXT("TROPHY ROOM"));
            // Trophy silhouette with inset handles and a stepped plinth.
            for(int I=0;I<52;I++)Box(161+I*.67f,234+I*1.45f,109-I*1.34f,1.8f,Amber);
            for(float Side:{-1.f,1.f}){
                Line(215+51*Side,245,215+74*Side,245,Amber,6);
                Line(215+74*Side,245,215+62*Side,276,Amber,6);
                Line(215+62*Side,276,215+26*Side,293,Amber,6);
            }
            Box(208,301,15,26,Amber);Box(184,324,63,8,Amber);
            Text(FString::Printf(TEXT("%02d"),Save.Cups),316,220,108,Amber);
            Text(TEXT("CIRCUIT CUPS"),144,348,25,Milk);
            Text(FString::Printf(TEXT("%d    RACE WINS"),Save.Wins),89,422,35,Milk);
            Text(TEXT("Win the series to earn a cup and 2,000 CR."),90,507,22,Ash);
            Button(678,TEXT("BACK"));Frame(TEXT("PERSONAL BESTS     /     HIGHEST MEDAL"));
            const TCHAR* Medals[]={TEXT("-"),TEXT("BRONZE"),TEXT("SILVER"),TEXT("GOLD")};
            for(int I=0;I<10;I++){
                float Y=264+48*I;
                Text(Tour[I].Name,811,Y,22,Milk);
                Text(Save.Times[I]?Clock(Save.Times[I]):TEXT("--:--.--"),1194,Y,21,Ash,true);
                Text(Medals[Save.Medals[I]],1391,Y,20,Save.Medals[I]==3?Amber:Cyan,true);
            }
        }else if(Page==DisplayPanel){
            Tag(TEXT("05    /    PREFERENCES"));Title(TEXT("DISPLAY"));
            int Width=VideoWidths[Pending.Size];
            auto Value=[](FString Str){return FString::Printf(TEXT("<  %s  >"),*Str);};
            Button(207,TEXT("Window"),Value(Width?FString::Printf(TEXT("%d x %d"),Width,Width*9/16):TEXT("Borderless")));
            Button(276,TEXT("Render scale"),Value(FString::Printf(TEXT("%d%%"),RenderPercents[Pending.Scale])));
            Button(345,TEXT("Scene detail"),Value(DetailNames[Pending.Detail]));
            Button(414,TEXT("Frame limit"),Value(Pending.FPS?FString::Printf(TEXT("%d FPS"),FrameRates[Pending.FPS]):TEXT("Unlimited")));
            Button(483,TEXT("Vertical sync"),Value(Pending.Sync?TEXT("On"):TEXT("Off")));
            Button(552,TEXT("Apply and save"));Button(621,TEXT("Restore defaults"));Button(690,TEXT("Back"));
            Frame(TEXT("PICTURE SETTINGS"));
            Text(TEXT("Borderless fills your desktop."),811,280,24,Milk);
            Text(TEXT("A lower render scale improves frame rate."),811,337,24,Milk);
            Text(TEXT("Menus stay at the window resolution."),811,377,24,Ash);
            Text(TEXT("Scene detail controls shadows, fog and clouds."),811,434,24,Milk);
            Text(TEXT("Vertical sync can reduce screen tearing."),811,491,24,Milk);
            if(GEngine->GameViewport&&GEngine->GameViewport->Viewport){
                const FIntPoint Live=GEngine->GameViewport->Viewport->GetSizeXY();
                Text(FString::Printf(TEXT("Current viewport   %d x %d"),Live.X,Live.Y),811,578,24,Ash);
            }
            Text(TEXT("Apply to keep changes. Back cancels edits."),811,652,23,Cyan);
        }else if(Page==Options||Page==Controls){
            Tag(TEXT("05    /    PREFERENCES"));Title(Page==Options?TEXT("SETTINGS"):TEXT("KEY BINDINGS"));
            if(Page==Options){
                const TCHAR* Labels[]={TEXT("AI difficulty"),TEXT("Master volume"),TEXT("Music"),TEXT("Sound effects"),TEXT("Motion blur"),TEXT("Camera shake")};
                for(int I=0;I<6;I++){
                    FString Val=I==0?(Save.Level==0?TEXT("Rookie"):Save.Level==1?TEXT("Sport"):TEXT("Pro")):I<4?FString::Printf(TEXT("%d%%"),Save.Volume[I-1]*10):(I==4?Save.Blur:Save.Bumps)?TEXT("On"):TEXT("Off");
                    Button(191+65*I,Labels[I],FString::Printf(TEXT("<   %s   >"),*Val),56);
                }
                Button(581,TEXT("Key bindings"),TEXT(""),56);Button(646,TEXT("Display"),TEXT(""),56);Button(711,TEXT("Back"),TEXT(""),56);
            }else{
                for(int I=0;I<9;I++)Button(192+I*53,Tasks[I],Rebind==I?TEXT("Press a key..."):Bindings[Save.Keys[I]],48,22);
                Button(673,TEXT("Restore defaults"),TEXT(""),48,22);Button(726,TEXT("Back"),TEXT(""),48,22);
            }
            Frame(TEXT("DRIVING GUIDE"));
            const TCHAR* Guide[]={TEXT("Right trigger     /     Accelerate"),TEXT("Left trigger       /     Air brake"),TEXT("Left stick           /     Steer"),TEXT("A or Cross         /     Boost"),TEXT("Start                  /     Pause")};
            for(int I=0;I<5;I++)Text(Guide[I],811,268+I*47,24,Milk);
            Text(TEXT("Arrow keys and Left Shift also drive and boost."),811,532,22,Ash);
            Text(TEXT("Assigning a used key swaps the two actions."),811,574,22,Ash);
            Text(TEXT("Difficulty takes effect on the next race."),811,616,22,Ash);
            Text(TEXT("Blue chevrons refill boost. Amber ramps launch you."),811,658,22,Cyan);
        }else if(Page==Pause){
            Tag(Tour[Route].Region);Title(TEXT("PAUSED"));
            Text(Tour[Route].Name,86,224,36,Milk);
            Button(337,TEXT("RESUME"));Button(408,TEXT("RESTART RACE"));Button(479,TEXT("SETTINGS"));Button(550,TEXT("RETURN TO MENU"));
            Text(TEXT("Leaving discards the unfinished race."),89,665,21,Ash);
        }else{
            Tag(Tour[Route].Name);
            Title(Place==1?TEXT("VICTORY"):FString::Printf(TEXT("FINISH    P%d"),Place));
            Text(Clock(Timer),84,213,56,Milk);
            Text(PB?TEXT("PERSONAL BEST"):FString::Printf(TEXT("BEST    %s"),*Clock(Best)),88,286,21,Cyan);
            Text(FString::Printf(TEXT("+ %d CR     %s"),Reward,Place==1?TEXT("/   GOLD"):Place==2?TEXT("/   SILVER"):Place==3?TEXT("/   BRONZE"):TEXT("")),85,349,35,Amber);
            if(Series){
                Standings();
                Text(SeriesRank==1&&Save.Next==10?TEXT("CHAMPION   /   CUP + 2,000 CR INCLUDED"):FString::Printf(TEXT("+ %d POINTS     /     CIRCUIT RANK   %d"),ScoreTable[Place-1],SeriesRank),88,423,22,Milk);
            }else{
                Frame(TEXT("LAP REPORT"));
                for(int I=0;I<3;I++)Text(FString::Printf(TEXT("LAP %d      /      %s"),I+1,*Clock(Splits[I]-(I?Splits[I-1]:0))),819,301+I*95,38,Milk);
            }
            Button(523,Series?TEXT("CIRCUIT STANDINGS"):TEXT("RACE AGAIN"));Button(593,TEXT("GARAGE"));Button(663,TEXT("MAIN MENU"));
        }
        return;
    }
