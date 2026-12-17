        // Large installations sit in cleared pockets along the route. Their complete
        // footprint must be clear of both the active turn and adjacent legs.
        if(SiteSide){
            double Side=SiteSide;
            FVector R=Side*(Pos(SiteS,1,0)-Pos(SiteS,0,0)),F=R^Up;
            auto P=Pos(SiteS,Side*(Edge(SiteS)+43.),0.);
            double Scale=Random(.82,1.11);
            auto Q=[&](double X,double Y,double Z){return P+F*(X*Scale)+R*(Y*Scale)+Up*(Z*Scale);};
            auto PartBox=[&](int Mat,double X,double Y,double Z,double A,double D,double H,FLinearColor C){
                B[Mat].Box(Q(X,Y,Z),F*(Scale*A),R*(Scale*D),Up*(Scale*H),C);
            };
            auto Circle=[&](int Mat,double X,double Y,double Z,double Radius,double Tube,FLinearColor C){
                for(int I=0;I<28;I++){
                    double A=Tau*I/28.,D=Tau*(I+1)/28.;
                    Beam(Mat,Q(X+Radius*cos(A),Y+Radius*sin(A),Z),Q(X+Radius*cos(D),Y+Radius*sin(D),Z),Tube,Tube,C,5);
                }
            };
            auto Antenna=[&](double X,double Y,double Z,double H){
                Beam(3,Q(X,Y,Z),Q(X,Y,Z+H),.33,.12,Steel);
                for(int J=0;J<3;J++)
                    Beam(3,Q(X-1.2,Y,Z+H-1.-J*1.63),Q(X+1.2,Y,Z+H-1.-J*1.63),.097,.097,Ink,4);
                Beam(7,Q(X,Y,Z+H),Q(X,Y,Z+H+.63),.24,.24,RGB(0xff4324));
            };
            auto Deck=[&](double Z,double Length,double Width){
                PartBox(3,0,0,Z,Length,Width,.62,Steel);
                for(int J:{-1,1})for(int K:{-1,1}){
                    double X=J*(Length-2.),Y=K*(Width-1.);
                    Beam(3,Q(X,Y,-40.),Q(X,Y,Z),1.08,1.08,Ink,9);
                    Beam(3,Q(X,Y,Z-8.),Q(0,Y,Z),.42,.42,Steel,6);
                    Beam(3,Q(X,Y,Z-8.),Q(X,0,Z),.42,.42,Steel,6);
                }
                for(int J=-9;J<=9;J++){
                    auto Base=Q(J*Length/9.,-Width,Z);
                    Beam(3,Base,Base+Up*2.2,.073,.073,White,4);
                }
                for(double H:{1.5,2.12})Beam(3,Q(-Length,-Width,Z)+Up*H,Q(Length,-Width,Z)+Up*H,.081,.081,White,5);
            };
            auto Dome=[&](double X,double Y,double Z,double Radius,FLinearColor C){
                B[0].Grid(32,14,false,true,[&](double U,double T){
                    double A=U*Tau,D=T*1.564,Rad=Radius*cos(D);
                    return Sample{Q(X+Rad*cos(A),Y+Rad*sin(A),Z+Radius*sin(D)),FVector2D(U*5.,T*2.),C*float(.84+.14*T)};
                });
                Circle(3,X,Y,Z,Radius,.42,Steel);
                for(int K=0;K<12;K++){
                    double A=K*Tau/12.;
                    auto Arc=[&](double D){return Q(X+Radius*cos(D)*cos(A),Y+Radius*cos(D)*sin(A),Z+Radius*sin(D));};
                    for(int J=0;J<9;J++)Beam(3,Arc(J*Tau/36.),Arc((J+1)*Tau/36.),.091,.091,Steel,4);
                }
            };
            auto Windows=[&](double Lateral,double Z,int Count,double Step,double Height,FLinearColor C){
                for(int J=-Count;J<=Count;J++){
                    PartBox(3,Step*J,Lateral,Z,Step*.47,.32,Height+.18,Ink);
                    PartBox(5,Step*J,Lateral-.35,Z,Step*.39,.12,Height,C);
                    PartBox(6,Step*J,Lateral-.49,Z+Height*.76,Step*.34,.06,.104,C*float(Random(.4,1.17)));
                }
            };
            int Variant=(Block/900+Route)%3;
            if(Route==1||Route==4){
                // A receiving station with a framed parabolic reflector or polar observatory.
                Deck(6.,24.,12.);
                PartBox(0,0,0,11.,21.,10.,5.,White);
                PartBox(3,0,0,16.,22.,11.,.56,Steel);
                Windows(-10.,12.,7,2.61,1.38,RGB(0x44779c));
                PartBox(0,0,-10.3,8.4,21.,.27,.31,Route==4?RGB(0xe76124):Glow);
                Antenna(-17.,6.,16.,11.);Antenna(17.,5.,16.,14.);
                if(Route==4){
                    Dome(0,0,16.,11.,White);
                    for(int J:{-1,1})Dome(J*14.,-5.,16.,3.2,RGB(0xc04f27));
                    for(int K=0;K<4;K++)PartBox(0,-18.+K*11.,-11.,6.,2.11,2.,2.,K%2?White:RGB(0xcf4518));
                }else{
                    auto Axis=(-R+Up*Random(.43,1.34)+F*Random(-.42,.42)).GetSafeNormal();
                    auto Lateral=(Axis^Up).GetSafeNormal(),Vertical=Axis^Lateral;
                    auto Hub=Q(0,0,37.);
                    Beam(3,Q(0,0,16.),Hub,3.8,1.3,Steel,16);
                    auto Dish=[&](double A,double T){return Hub+Axis*(5.*T*T)+(Lateral*cos(A)+Vertical*sin(A))*(16.*T);};
                    B[0].Grid(48,12,true,true,[&](double U,double T){
                        return Sample{Dish(U*Tau,.01+.99*T),FVector2D(8.*U,3.*T),White};
                    });
                    for(int J=0;J<24;J++){
                        double A=Tau*J/24.;
                        Beam(3,Dish(A,1.),Dish(A+Tau/24.,1.),.28,.28,Steel,7);
                        Beam(3,Hub-Axis*2.,Dish(A,1.),.19,.19,Ink,6);
                        if(J%6==0)Beam(3,Dish(A,1.),Hub+Axis*14.,.17,.17,Steel,6);
                    }
                    Beam(0,Hub+Axis*12.,Hub+Axis*16.,.85,.85,White,10);
                }
            }else if(Route==2){
                // Split-level mountain lodges with overhanging roofs, shutters and galleries.
                int Floors=2+Variant;
                PartBox(2,0,0,1.,18.,11.,7.,RGB(0x746856));
                for(int J=0;J<Floors;J++){
                    double Z=8.+J*4.2;
                    PartBox(2,0,0,Z+1.96,17.,10.,2.1,RGB(0x89432a));
                    PartBox(0,0,-11.,Z,18.,2.6,.28,RGB(0x51342b));
                    Windows(-10.,Z+2.,5,2.91,1.27,RGB(0xffad55));
                    for(int K=-15;K<=15;K++){
                        Beam(2,Q(K,-13.,Z),Q(K,-13.,Z+1.54),.114,.114,RGB(0x5b3824),5);
                        if(K%5==0)PartBox(2,K,-12.,Z+2.,.24,.32,2.1,RGB(0x48251c));
                    }
                    PartBox(2,0,-13.,Z+1.61,18.,.24,.18,White);
                }
                double Eave=8.+Floors*4.2;
                for(int Dir:{-1,1}){
                    B[3].Face(Q(-21,Dir*15.,Eave),Q(21,Dir*15.,Eave),Q(21,0,Eave+10.),Q(-21,0,Eave+10.),RGB(0x576865));
                    for(int K=-20;K<=20;K+=2)
                        Beam(3,Q(K,Dir*15.,Eave),Q(K,0,Eave+10.),.15,.15,Steel,4);
                    B[2].Face(Q(Dir*17.,-15.,Eave),Q(Dir*17.,15.,Eave),Q(Dir*17.,0,Eave+10.),Q(Dir*17.,0,Eave+10.),RGB(0x673c28));
                }
                PartBox(2,11,4,Eave+5.,1.7,1.4,8.,RGB(0x60594e));
            }else if(Route==3){
                // Hyperboloid cooling stacks, hot inspection gallery and service ladders.
                double H=68.+Variant*16.;
                auto Skin=[&](double A,double T){
                    double Radius=10.+31.*FMath::Square(T-.63);
                    return Q(Radius*cos(A),Radius*sin(A),H*T+6.);
                };
                B[2].Grid(56,34,false,true,[&](double U,double T){
                    return Sample{Skin(U*Tau,T),FVector2D(U*9.,T*6.),MixColor(RGB(0x664538),RGB(0xb1a293),T)};
                });
                for(int K=0;K<24;K++){
                    double A=K*Tau/24.;
                    Beam(3,Skin(A,0.),Skin(A+.19,0.)-Up*18.,.53,.53,Steel,7);
                    Beam(3,Skin(A,0.),Skin(A-.19,0.)-Up*18.,.53,.53,Steel,7);
                    Beam(6,Skin(A,1.),Skin(A+Tau/24.,1.),.38,.38,Glow,8);
                    if(K%4==0)for(int J=0;J<12;J++)Beam(3,Skin(A,J/12.),Skin(A,(J+1)/12.),.26,.26,Ink,5);
                }
                Circle(3,0,0,H*.65+6.,10.65,.48,Steel);
                Circle(6,0,0,H*.65+6.9,10.35,.18,Glow);
            }else if(Route==5){
                // Setback towers with curved glazed curtain walls, spandrels and fins.
                int Floors=13+Variant*6;
                for(int K=0;K<Floors;K++){
                    double Z=K*4.6,D=19.-5.*(K>Floors*.62);
                    Beam(5,Q(0,0,Z-1),Q(0,0,Z+4.),D*Scale,D*Scale,RGB(0x233357),24);
                    Beam(3,Q(0,0,Z+4.),Q(0,0,Z+4.6),D*Scale+.6,D*Scale+.6,Steel,24);
                    for(int J=0;J<32;J++){
                        double A=J*Tau/32.;
                        auto Vtx=[&](double U,double H){return Q((D+.25)*sin(U),-(D+.25)*cos(U),Z+H);};
                        Beam(3,Vtx(A,0.),Vtx(A,4.),.121,.121,Steel,4);
                        if(Random(0,1)>.39)B[6].Face(Vtx(A,.72),Vtx(A+.15,.72),Vtx(A+.15,3.14),Vtx(A,3.14),RGB(Variant==2?0xf69a75:0x65cef4)*float(Random(.11,.65)));
                    }
                    if(K%6==0)Circle(6,0,0,Z+4.,D+.74,.24,Glow);
                }
                Antenna(0,0,Floors*4.6,23.);
            }else if(Route==6){
                // Stepped sanctuary with a colonnade and hammered gold roof.
                for(int K=0;K<12;K++){
                    double Width=25.-K*.87;
                    PartBox(2,0,0,2.*K,Width,Width,1.04,MixColor(Stone,Road,Random(.3,.92)));
                    PartBox(0,0,0,2.*K+1.,Width+.19,Width+.19,.21,RGB(0x96532b));
                    for(int J=-4;J<5;J++)PartBox(2,J*1.08,-Width-.63,2.*K,.52,1.5,.82,Road);
                }
                for(int I=-3;I<=3;I++)for(int J:{-1,1}){
                    Beam(2,Q(I*3.8,J*10.,22.),Q(I*3.8,J*10.,35.),1.12,.86,Road,14);
                    Beam(0,Q(I*3.8,J*10.,33.2),Q(I*3.8,J*10.,35.),1.38,1.56,RGB(0xce8d37),14);
                }
                PartBox(2,0,0,36.,16.,14.,1.3,Stone);
                Dome(0,0,37.,11.5,RGB(0xf5b345));
                Beam(0,Q(0,0,48.),Q(0,0,56.),.8,.03,RGB(0xefc477),12);
            }else if(Route==7){
                // A fractured glowing basalt fan with mineral veins and branches.
                for(int K=0;K<26;K++){
                    double X=Random(-24.,24.),Y=Random(-13.,16.),H=Random(13.,53.)+.63*Y;
                    double A=Random(-.2,.28);
                    auto End=Q(X+H*A,Y,H);
                    double Rad=Random(1.4,4.);
                    Beam(2,Q(X,Y,-4),End,Rad*1.32,Rad,Stone,6);
                    Beam(6,End,End+Up*.23,Rad,Rad,Glow*.59f,6);
                    Beam(2,End+Up*.24,End+Up*1.92,Rad,Rad*.86,Stone,6);
                    for(int J=0;J<4;J++){
                        auto Vtx=End+Up*1.92;
                        auto Shoot=Vtx+FVector(Random(-2.,2.),Random(-2.,2.),Random(2.,9.));
                        Beam(0,Vtx,Shoot,.23,.071,Steel,5);
                        Beam(6,Shoot,Shoot+Up*1.43,.62,.12,RGB(0x4deede),7);
                    }
                }
            }else if(Route==8){
                double H=34.+Variant*7.;
                Deck(5.,12.,12.);
                Beam(0,Q(0,0,5.),Q(0,0,H),6.5,3.76,White,24);
                for(int I=0;I<4;I++){
                    double Z=6.+(H-6.)*I*.25;
                    Beam(0,Q(0,0,Z),Q(0,0,Z+3.),6.63-I*.65,6.43-I*.65,RGB(0xb93220),24);
                }
                Beam(3,Q(0,0,H),Q(0,0,H+1.4),7.,7.,Ink,20);
                Beam(7,Q(0,0,H+1.4),Q(0,0,H+5.2),3.46,3.46,RGB(0xffb54e),16);
                Beam(3,Q(0,0,H+5.2),Q(0,0,H+9.),5.,.28,RGB(0xa93927),18);
                Circle(0,0,0,H+3.,6.3,.115,White);
                for(int I=0;I<12;I++){
                    auto U=Q(4.*cos(Tau*I/12.),4.*sin(Tau*I/12.),H+1.2);
                    Beam(3,U,U+Up*4.,.19,.19,Ink,7);
                }
                Antenna(0,0,H+8.,8.);
            }else if(Route==9){
                // Segmented magnetic drums and counter-braced vertical power conduits.
                Deck(7.,21.,20.);
                for(int I=0;I<4;I++){
                    double Z=14.+I*15.;
                    Beam(5,Q(0,0,Z-8.),Q(0,0,Z+7.),6.,6.,RGB(0x297780),16);
                    Circle(6,0,0,Z,12.+I*1.8,.62,Glow);
                    for(int J=0;J<16;J++){
                        double A=J*Tau/16.;
                        auto Outer=Q((12.+I*1.8)*cos(A),(12.+I*1.8)*sin(A),Z);
                        Beam(3,Q(0,0,Z+7.),Outer,.64,.48,Steel,6);
                        Beam(0,Outer,Outer+Up*4.3,1.4,1.17,White,7);
                        Beam(6,Outer+Up*4.3,Outer+Up*4.63,1.18,1.18,Glow,7);
                    }
                }
                Antenna(0,0,65.,22.);
            }
        }
