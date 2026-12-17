        // Grandstands flank the timing gantry. Crowd and fabric vary by venue.
        if(Block==0||Block==5700)for(int Side:{-1,1})for(int Unit=0;Unit<3;Unit++){
            double S=Block?5980.-Unit*40.:20.+Unit*40.;
            auto Radial=(Pos(S,1,0)-Pos(S,0,0))*Side,Fwd=Radial^Up;
            auto P=Pos(S,Side*(Edge(S)+11.),0.);
            auto AtSeat=[&](double X,double Y,double Z){return P+Fwd*X+Radial*Y+Up*Z;};
            auto Slab=[&](int Mat,FVector Q,double X,double Y,double Z,FLinearColor C){
                B[Mat].Box(Q,Fwd*X,Radial*Y,Up*Z,C);
            };
            FLinearColor Team=Unit==1?White:Glow,Clothes[]={RGB(0xb64119),RGB(0x1e6173),White,Ink,Steel,Glow,RGB(0xdc882b),Stone};
            for(int J=0;J<6;J++){
                double Y=J*2.65,Z=J*1.66+2.4;
                Slab(0,AtSeat(0,Y,Z*.5-2.),19.4,1.4,Z*.5+2.,J%2?Steel:Ink);
                Slab(0,AtSeat(0,Y,Z),19.46,1.43,.16,White);
                for(int K=-13;K<14;K++){
                    if(K%7==0||Random(0,1)<.23)continue;
                    auto Q=AtSeat(1.38*K+Random(-.21,.21),Y+Random(-.51,.38),Z+.18);
                    double H=Random(1.36,1.85);
                    auto Suit=Clothes[Rand.RandRange(0,7)];
                    Beam(0,Q,Q+Up*(H*.49),.19,.23,Ink,5);
                    Beam(0,Q+Up*H*.37,Q+Up*(H-.25),.22,.31,Suit,6);
                    Beam(0,Q+Up*(H-.28),Q+Up*H,.17,.132,Random(0,1)>.55?RGB(0xc98a59):RGB(0x694334),6);
                    for(int K2:{-1,1}){
                        auto A=Q+Up*(H-.41)+Fwd*(K2*.24);
                        Beam(0,A,A+Fwd*(K2*.18)-Radial*.24+Up*Random(-.44,.69),.113,.078,Suit,4);
                    }
                }
            }
            Slab(3,AtSeat(0,-1.51,1.82),19.35,.24,1.5,Ink);
            Slab(6,AtSeat(0,-1.79,2.91),19.35,.09,.096,Glow);
            for(int K=-3;K<=3;K++)Beam(0,AtSeat(K*5,-1.78,.86),AtSeat(K*5+1.15,-1.78,2.41),.46,.46,Team,4);
            for(int J:{-1,1}){
                auto A=AtSeat(J*18.,15.,21.);
                Beam(3,AtSeat(J*18.,15.,-3),A,.59,.32,Steel);
                Beam(3,A,AtSeat(J*18.,-2.,17.),.146,.146,Steel);
                Beam(6,A,A+Up*1.1,.16,.16,Glow);
            }
            for(int K=0;K<15;K++){
                auto Roof=[&](int I,double T){return AtSeat(-19.+38.*I/15.,16.-18.*T,18.-3.*T+1.63*T*T-1.34*sin(I*UE_DOUBLE_PI/15.));};
                for(int J=0;J<5;J++)B[0].Face(Roof(K,J*.2),Roof(K+1,J*.2),Roof(K+1,(J+1)*.2),Roof(K,(J+1)*.2),K%5?Team:Ink);
                Beam(3,Roof(K,1.),Roof(K+1,1.),.12,.12,Steel,5);
            }
        }
        // A sequence of rotating segmented accelerator collars in the final round.
        if(Route==9){
            double S=Block+160.;
            if(!Bore(S)&&!ForkRatio(S)){
                double Radius=Edge(S)+10.;
                auto CentrePt=Pos(S,0,2.);
                FRouteBatch Collar[2];
                for(int I=0;I<72;I++){
                    auto Arc=[&](double F,double R,double Z){return FVector(Z,R*cos(Tau*F/72.),R*sin(Tau*F/72.));};
                    auto& Sh=Collar[0];auto& Light=Collar[1];
                    double R=Radius+(I%6?3.:4.2);
                    for(int K:{-1,1})Sh.Face(Arc(I,Radius,K*1.35),Arc(I+1,Radius,K*1.35),Arc(I+1,R,K*1.35),Arc(I,R,K*1.35),I%6?Steel:White);
                    Sh.Face(Arc(I,Radius,-1.36),Arc(I,Radius,1.36),Arc(I+1,Radius,1.36),Arc(I+1,Radius,-1.36),Ink);
                    if(I%6)Light.Face(Arc(I,Radius+.54,-1.43),Arc(I+1,Radius+.54,-1.43),Arc(I+1,Radius+1.15,-1.43),Arc(I,Radius+1.15,-1.43),Glow);
                }
                auto* Ring=Part<UProceduralMeshComponent>(Stage);CourseMesh.Add(Ring);
                Ring->SetCollisionEnabled(ECollisionEnabled::NoCollision);Ring->SetCanEverAffectNavigation(false);
                for(int J=0;J<2;J++){
                    auto& M=Collar[J];
                    Ring->CreateMeshSection_LinearColor(J,M.Points,M.Index,M.Normals,M.UV,M.Colors,M.Tans,false,false);
                    Ring->SetMaterial(J,Surfaces[J?6:3]);
                }
                Ring->SetWorldLocation(CentrePt*100.);
                Rotors.Add({Ring,Facing(S).Quaternion(),Block%600?.33:-.33});
            }
        }
        // Infrastructure follows the curve so even the widest sections of a fork stay clear.
        if(Route==5||Route==8||Route==9||Route==2){
            double S=Block+80.;
            if(!Bore(S)&&!ForkRatio(S)){
                double Width=Edge(S)+10.;
                auto Out=Pos(S,1,0)-Pos(S,0,0),Fwd=Out^Up;
                if(Route==8){
                    // Cable stays are sampled along the verge to respect the road curvature.
                    for(int Side:{-1,1}){
                        auto RootPt=Pos(S,Width*Side,0.);
                        auto Pylon=RootPt+Up*54.-Out*Side*10.;
                        Beam(0,RootPt-Up*49.,Pylon,2.75,.98,White,8);
                        Beam(6,Pylon,Pylon+Up*1.5,.67,.65,RGB(0xff3212),8);
                        for(int Dir:{-1,1})for(int J=0;J<7;J++){
                            double U=S+Dir*(14.+J*8.);
                            auto Foot=Pos(U,(Edge(U)+5.)*Side,1.16);
                            Beam(0,Pylon-Up*(16.-2.*J),Foot,.119,.089,White,6);
                        }
                    }
                    Beam(0,Pos(S,-Width+8,43),Pos(S,Width-8,43),1.14,1.14,White,6);
                }else if((Route==5&&Block%600==0)||Route==2){
                    double H=Route==5?33.+Random(0,21):26.;
                    auto Mid=Pos(S,0,H);
                    for(int Side:{-1,1}){
                        auto Q=Mid+Out*(Side*Width);
                        for(int Dir:{-1,1}){
                            auto U=Q+Fwd*(Dir*3.);
                            Beam(Route==2?2:3,U-Up*(H+4.),U,1.23,.89,Route==2?RGB(0x6e4a31):Steel,8);
                            Beam(3,U-Up*10.,U-Out*Side*8.,.58,.58,Steel,6);
                        }
                    }
                    B[3].Box(Mid,Out*(Width+9.),Fwd*4.,Up*1.37,Ink);
                    B[3].Box(Mid+Up*6.,Out*(Width+9.),Fwd*4.,Up*.54,Steel);
                    for(int I=-10;I<10;I++){
                        auto U=Mid+Out*(I*Width*.1);
                        auto D=U+Out*(Width*.1);
                        for(int J:{-1,1}){
                            auto F=Fwd*(J*3.8);
                            Beam(0,U+F,U+F+Up*6.,.21,.21,Steel,5);
                            Beam(0,U+F,D+F+Up*6.,.19,.19,Route==2?RGB(0xa87649):White,5);
                        }
                        if(Route==5)B[6].Box(U+Up*3.,Out*(Width*.043),Fwd*3.4,Up*1.6,RGB(0xffb963)*float(Random(.09,.65)));
                    }
                }
            }
        }
        if(Route==5||Route==7||Route==9||Route==6)for(int K=0;K<6;K++){
            double U=Block+K*50.+20.,Side=(K%2)?1.:-1.;
            if(Bore(U)||ForkRatio(U)>.01)continue;
            double W=Edge(U)+5.;
            auto A=Pos(U,Side*W,0.),D=Pos(U,Side*(W-9.),11.);
            if(Route==7){
                auto C=Pos(U,Side*(W+1.),0.);
                for(int I=0;I<7;I++){
                    auto Root=C+FVector(Random(-1,1),Random(-1,1),0);
                    auto End=Root+Up*Random(2.,7.)+FVector(Random(-2,2),Random(-2,2),0);
                    Beam(2,Root-Up,End,.21,.073,Stone,5);
                    Beam(6,End,End+Up*.68,.39,.14,I%2?Glow:RGB(0x33eec6),6);
                }
            }else{
                Beam(3,A-Up*2.,A+Up*11.86,.37,.21,Steel,8);
                Beam(3,A+Up*11.6,D,.29,.21,Ink,6);
                Beam(6,D,D+Up*.13,.73,.57,MixColor(Glow,White,.47),10);
            }
        }
