        // Different densities within a lap create open views and enclosed corridors.
        for(int Side:{-1,1})for(int Cell=0;Cell<20;Cell++){
            double S=Block+Cell*15.+Random(1.,14.);
            if(S<131||S>5869||Bore(S))continue;
            if(Side==SiteSide&&S>SiteS-86.&&S<SiteS+52.)continue;
            double Fringe=Edge(S)+4.;
            FVector Radial=Side*(Pos(S,1,0)-Pos(S,0,0)),Fwd=Radial^Up;
            double District=.5+.5*sin(.008*S+Side*2.+Route);
            auto P=Pos(S,(Fringe+Random(19,41))*Side,0.);
            auto Facade=[&](int Mat,FVector CentrePt,double Width,double Depth,double Height,FLinearColor Tone){
                B[Mat].Box(CentrePt,Fwd*Width,Radial*Depth,Up*Height,Tone);
            };
            if(Route==1){
                if(Cell%7==1){
                    P+=Radial*(12.+District*15.);
                    double Height=Random(49,78);
                    auto A=P+Up*Height;
                    Beam(0,P-Up*6,A,3.,1.35,White,18);
                    Beam(3,P-Up*2,P+Up*4,5.,4.,Steel,14);
                    for(int I=0;I<3;I++)Beam(0,A-Up*(7.+I*2.),A-Up*(6.+I*2.),1.67,1.67,RGB(0xc73715),18);
                    Facade(0,A,2.31,5.9,2.04,White);
                    Facade(3,A+Up*1.63,2.4,3.8,.29,Ink);
                    for(int I=-3;I<=3;I++)Facade(3,A+Fwd*2.33+Radial*I,.071,.25,.67,Ink);
                    Beam(7,A+Up*2.,A+Up*2.65,.22,.22,RGB(0xff2311));
                    Beam(0,A-Radial*5.,A-Radial*10.,2.5,.58,White,18);
                    // Three airfoils in local YZ, each with a twisted spar and painted tip.
                    FRouteBatch Blades;
                    for(int J=0;J<3;J++){
                        double D=J*Tau/3.;
                        FVector Along(0,cos(D),sin(D)),Across(0,-sin(D),cos(D));
                        Blades.Grid(10,13,false,true,[&](double U,double T){
                            double A1=Tau*U,Radius=.18+1.74*pow(1.-T,.71);
                            auto Q=Along*(1.+T*Height*.54)+Across*(cos(A1)*Radius+2.*T*T)+FVector(.33*sin(A1)+.69*cos(A1)*(1.-T),0,0);
                            return Sample{Q,FVector2D(U,T*6),T>.835&&T<.925?RGB(0xe74326):White};
                        });
                    }
                    auto* Prop=Part<UProceduralMeshComponent>(Stage);CourseMesh.Add(Prop);
                    Prop->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Prop->SetCanEverAffectNavigation(false);
                    Prop->CreateMeshSection_LinearColor(0,Blades.Points,Blades.Index,Blades.Normals,Blades.UV,Blades.Colors,Blades.Tans,false,false);
                    Prop->SetMaterial(0,Surfaces[0]);Prop->SetWorldLocation((A-Radial*7.35)*100.);
                    Rotors.Add({Prop,Radial.Rotation().Quaternion(),Random(.54,1.12)});
                }else if(District>.16){
                    auto A=P+Up*1.7,D=A+Radial*10.+Up*3.;
                    for(int J:{-1,1})Beam(3,P+Fwd*(J*4.)-Up*2,A+Fwd*(J*4.)+Radial*5.+Up*1.5,.25,.25,Steel);
                    for(int I=-3;I<4;I++){
                        auto V0=A+Fwd*(2.*I);
                        B[5].Face(V0,V0+Fwd*1.93,D+Fwd*(I*2.+1.93),D+Fwd*(I*2.),RGB(0x284c76));
                        Beam(0,V0,D+Fwd*(I*2.),.048,.048,White,4);
                    }
                    for(int I=0;I<6;I++){
                        auto Q=A+(D-A)*(I*.2);
                        Beam(0,Q-Fwd*6.,Q+Fwd*8.,.036,.036,White,4);
                    }
                }
            }else if(Route==2){
                for(int J=0;J<4;J++){
                    if(District<.23&&J>1)continue;
                    double H=Random(11.,31.)*(.76+J*.19);
                    auto RootPt=Pos(S,Side*(Fringe+Random(9.,19.)+J*13.),0.)+Fwd*Random(-7.,7.);
                    if(!Clear(RootPt,4.))continue;
                    auto Tip=RootPt+Up*H+Fwd*Random(-1.5,1.5);
                    Beam(2,RootPt-Up*4.,Tip,.32+H*.012,.075,RGB(0x523a2f),7);
                    double Seed=Random(0.,Tau);
                    auto Green=MixColor(RGB(0x113832),RGB(0x60814a),Random(.05,.78));
                    // Downturned branch fans with sagging tips instead of stacked cones.
                    for(int Tier=0;Tier<11;Tier++){
                        double T=Tier/11.,R=(.94-T*.87)*H*.19+.51;
                        auto Crown=RootPt+(Tip-RootPt)*(.23+T*.79);
                        for(int J2=0;J2<8;J2++){
                            double D=J2*Tau/8.+Seed+Tier*2.42+Random(-.15,.15);
                            auto Axis=FVector(cos(D),sin(D),0.),Cross=Axis^Up;
                            double Span=R*Random(.63,1.27);
                            auto End=Crown+Axis*Span-Up*(Random(.081,.34)*Span);
                            auto MidPt=Crown+Axis*(Span*.54)+Up*(.32*Span);
                            for(int Sign:{-1,1}){
                                auto Wing=End-Axis*(.22*Span)+Cross*(Sign*.36*Span)-Up*(.23*Span);
                                auto Tint=Green*float(Random(.62,1.39)*(.76+.56*T));
                                if(Sign>0)B[2].Face(Crown+Up*(R*.47),MidPt,End,Wing,Tint,3.);
                                else B[2].Face(Crown+Up*(R*.47),Wing,End,MidPt,Tint,3.);
                            }
                        }
                    }
                }
                if(Cell%3==0){
                    auto RootPt=Pos(S,Side*(Fringe+4.),.18);
                    for(int J=0;J<16;J++){
                        auto End=RootPt+FVector(Random(-2.,2.),Random(-2.,2.),Random(.65,1.8));
                        Beam(2,RootPt-Up*.45,End,.28,.03,RGB(0x657742)*float(Random(.69,1.22)),4);
                    }
                }
            }else if(Route==4){
                if(District>.14)for(int J=0;J<4;J++){
                    double H=Random(16.,64.)*(.62+District*.76);
                    auto Foot=Pos(S,Side*(Fringe+12.+J*7.),-5.)+Fwd*Random(-6.,6.);
                    auto Tip=Foot+Up*H+Radial*Random(1.,17.)+Fwd*Random(-8.,8.);
                    if(!Clear(Foot,8.))continue;
                    double R=Random(3.1,8.2),Seed=Random(0.,Tau);
                    FVector Rim[7],Crest[7];
                    for(int K=0;K<7;K++){
                        double D=K*Tau/7.+Seed;
                        auto Out=(Radial*cos(D)+Fwd*sin(D))*(R*Random(.77,1.22));
                        Rim[K]=Foot+Out;
                        Crest[K]=Tip+Out*Random(.24,.72)-Up*Random(1.,.19*H);
                    }
                    for(int K=0;K<7;K++){
                        int Next=(K+1)%7;
                        auto C=MixColor(RGB(0x357a98),RGB(0xb7eef6),Random(.16,.8));
                        B[K%3?0:5].Face(Rim[K],Rim[Next],Crest[Next],Crest[K],C,12.);
                        B[1].Face(Crest[K],Crest[Next],Tip,Tip,RGB(0xe7f4fa));
                        if(K%2==0)Beam(6,Crest[K],Rim[K]+(Crest[K]-Rim[K])*.73,.041,.008,RGB(0x91e6ff)*.33f,4);
                    }
                }
            }else if(Route==7){
                for(int J=0;J<3;J++){
                    double H=J==0?Random(4.,11.):Random(17.,46.);
                    auto RootPt=Pos(S,(Fringe+J*15.+Random(8.,16.))*Side,-2.6)+Fwd*Random(-6.,6.);
                    auto Head=RootPt+Up*H+Radial*Random(-1.,4.);
                    double R=H*Random(.21,.34),Seed=Random(0.,Tau);
                    if(!Clear(RootPt,R+2.))continue;
                    auto Bio=MixColor(RGB(0x8b3cff),RGB(0x31fde3),Random(-.35,1.39));
                    B[2].Grid(12,7,false,true,[&](double U,double T){
                        double A=U*Tau;
                        auto Out=FVector(cos(A),sin(A),0.);
                        double Radius=R*(.088+.17*pow(2*T-1.,2.)+.028*cos(6*A));
                        return Sample{RootPt+(Head-RootPt)*T+Out*Radius+Fwd*(sin(T*Tau)*.088*R),FVector2D(U,T*3),MixColor(Stone,RGB(0x8b7492),T)};
                    });
                    auto Cap=[&](double A,double T){
                        double D=1.+.08*cos(4*A+Seed)+.048*sin(7*A);
                        return Head+FVector(cos(A),sin(A),0.)*(T*R*D)+Up*(R*(.51*(1.-T*T)+.071*sin(5*A+Seed)*T));
                    };
                    B[0].Grid(20,5,true,true,[&](double U,double T){return Sample{Cap(U*Tau,.01+.99*T),FVector2D(U*6.,T*2.),MixColor(RGB(0x361549),Bio,.16+.57*T)};});
                    for(int I=0;I<18;I++){
                        double A=I*Tau/18.,D=(I+1)*Tau/18.;
                        auto Rim=Cap(A,1.),Next=Cap(D,1.);
                        B[6].Face(Rim,Next,Next-Up*(.076*R),Rim-Up*(.076*R),Bio*.65f);
                        B[6].Face(Rim-Up*(.08*R),Next-Up*(.08*R),Head-Up*(.22*R),Head-Up*(.22*R),Bio*(I%2?.075f:.21f));
                        if(I%4==0)Beam(6,Rim,Rim-Up*(R*Random(.3,1.17)),.041,.011,Bio*.66f,4);
                    }
                }
            }
            else if(Route==3){
                // Process mains, furnace jackets, maintenance platforms and stacks.
                auto A=Pos(S,Side*(Fringe+6.),3.);
                auto D=Pos(S+19,Side*(Edge(S+19)+10.),3.);
                for(int J=0;J<2;J++){
                    auto U0=A+Up*J*2.43,U1=D+Up*J*2.43;
                    Beam(3,U0,U1,1.13,1.13,J?Steel:Ink,10);
                    Beam(0,U0,U0+(U1-U0)*.065,1.29,1.29,RGB(0x854526),12);
                    Beam(6,U0,U0+(U1-U0)*.024,1.31,1.31,Glow*.84f,10);
                }
                if(Cell%3==0){
                    double H=Random(34.,112.);
                    Beam(2,P-Up*8,P+Up*H,6.5,3.44,RGB(0x704f41),20);
                    for(int K=1;K<=5;K++){
                        double T=K*.19;
                        auto Q=P+Up*(H*T);
                        double R=6.7-T*3.;
                        Beam(3,Q,Q+Up*.9,R+.93,R+.93,Steel,16);
                        if(K>3)Beam(6,Q+Up*.92,Q+Up*1.84,R,R,Glow*.85f,16);
                    }
                    for(int J=0;J<8;J++){
                        double Angle1=J*Tau/8.;
                        auto Arm=FVector(cos(Angle1),sin(Angle1),0.);
                        Beam(3,P+Arm*6.,P+Arm*4.+Up*H,.34,.22,Ink,6);
                    }
                    auto Top=P+Up*H;
                    Beam(3,Top,Top+Up*3,4.25,4.56,Steel,20);
                    Beam(7,Top+Up*3.,Top+Up*3.25,3.97,3.9,RGB(0xff5710),16);
                }else if(Cell%3==1){
                    auto Q=P+Radial*14.;
                    double H=Random(16.,39.);
                    Facade(3,Q+Up*(H*.42),11.,11.,H*.59,RGB(0x764737));
                    for(int J=0;J<6;J++){
                        Facade(3,Q+Up*(J*H*.16),11.6,11.6,.43,Ink);
                        for(int K=-3;K<=3;K++)Facade(6,Q+Fwd*(K*2.93)-Radial*11.03+Up*(J*H*.16+1.33),1.2,.12,.58,Glow*float(Random(.09,.9)));
                    }
                }
            }else if(Route==8){
                if(Cell%4==0&&District>.27){
                    P+=Radial*Random(0.,25.);
                    auto Top=P+Up*Random(7.,19.);
                    auto Trim=MixColor(RGB(0xeaece2),RGB(0x8b3523),Random(-.47,1.5));
                    for(int J:{-1,1})for(int K:{-1,1}){
                        auto Foot=Top+Fwd*(10.*J)+Radial*(8.*K);
                        Beam(3,Foot-Up*57.,Foot,1.43,1.43,Steel,10);
                        Beam(0,Foot-Up*6.,Foot,1.47,1.47,RGB(0xd47828),10);
                        Beam(3,Foot-Up*15.,Foot-Fwd*(J*20.),.48,.48,Steel,6);
                        Beam(3,Foot-Up*15.,Foot-Radial*(K*16.),.48,.48,Steel,6);
                    }
                    Facade(3,Top,13.,11.,1.28,Steel);
                    Facade(0,Top+Up*1.28,13.1,11.1,.38,RGB(0xfc8b22));
                    if(Random(0,1)<.32){
                        for(int Q:{-1,1}){
                            auto Base=Top+Fwd*Q*5.;
                            Beam(0,Base,Base+Up*12.,4.15,4.15,Trim,16);
                            Beam(3,Base+Up*12.,Base+Up*13.,4.43,4.43,Steel,16);
                            Beam(6,Base+Up*8.,Base+Up*8.56,4.26,4.26,Glow*.41f,16);
                            Beam(3,Base+Up*13.,Base+Up*19.,.35,.35,Ink,8);
                        }
                        continue;
                    }
                    Facade(0,Top+Up*5.,8.6,6.6,3.4,Trim);
                    Facade(5,Top+Up*6.,8.85,6.85,1.33,RGB(0x144765));
                    Facade(3,Top+Up*8.9,9.5,7.,.59,Ink);
                    for(int K=-4;K<=4;K++)Facade(0,Top+Up*6.+Fwd*(K*2.)-Radial*6.89,.09,.16,1.43,White);
                    for(int K=0;K<5;K++){
                        auto Mast=Top+Fwd*(K*2.-4.)+Up*9.;
                        auto End=Mast+Up*Random(4.,17.);
                        Beam(3,Mast,End,.21,.12,Steel,8);
                        Beam(7,End,End+Up*.41,.21,.2,K%2?Glow:RGB(0xee2204),6);
                    }
                    if(Cell%8==0){
                        auto Base=Top+Fwd*11.;
                        Beam(0,Base,Base+Up*21.,1.6,.87,RGB(0xfac12c),8);
                        for(int I=0;I<7;I++){
                            auto U=Base+Up*(18.+I*.81)+Radial*(I*4.);
                            Beam(0,U,U+Radial*4.+Up*.81,.39,.39,RGB(0xffb12b),6);
                            Beam(0,U+Up*2.,U+Radial*4.+Up*2.81,.19,.19,White,5);
                            Beam(0,U,U+Radial*4.+Up*2.81,.13,.13,White,4);
                        }
                        auto Tip=Base+Up*23.7+Radial*28.;
                        Beam(3,Tip,Tip-Up*14.,.081,.081,Ink,5);
                    }
                }
                else if(Cell%3==1){
                    auto Waterline=Pos(S,Side*(Fringe+Random(9.,23.)),0.);
                    Waterline.Z=-4.;
                    Beam(0,Waterline-Up,Waterline+Up*3.,1.74,.93,RGB(0xe24b1d),10);
                    Beam(0,Waterline+Up*.96,Waterline+Up*1.63,1.59,1.59,White,10);
                    Beam(3,Waterline+Up*3.,Waterline+Up*6.7,.23,.18,Steel,8);
                    Beam(7,Waterline+Up*6.7,Waterline+Up*7.35,.39,.39,RGB(0xff3b06),7);
                }
            }else if(Route==5||Route==9){
                if(Cell%2==0||Route==5){
                    P+=Radial*Random(3.,35.);
                    double W=Random(6.,13.),H=Random(35.,149.)*(.64+.5*District);
                    auto Wall=MixColor(Stone,RGB(0x7787aa),Random(.05,.52));
                    auto Neon=Random(0,1)>.52?Glow:RGB(Route==5?0x3288ff:0x44baff);
                    if(!Clear(P,W*1.34))continue;
                    if(Route==9&&District<.35){
                        for(int I=0;I<3;I++){
                            auto A=P+Fwd*(I-1.)*4.;
                            double Z=H*(.85+I*.25);
                            Beam(3,A-Up*5.,A+Up*Z,2.22,1.16,Steel,9);
                            Beam(6,A+Up*Z*.35-Radial*1.96,A+Up*Z-Radial*1.17,.19,.15,Neon*.47f,7);
                            Beam(7,A+Up*Z,A+Up*(Z+3.),.53,.11,Neon,6);
                        }
                        continue;
                    }
                    if(Route==5||Cell%6==2){
                        Facade(5,P+Up*(H*.42),W,8.,H*.58,Wall);
                        Facade(3,P+Up*H,W*.79,6.,5.5,Wall);
                        Facade(6,P+Up*(H-.98),W+.09,8.1,.25,Neon);
                        for(int K:{-1,1}){
                            Facade(3,P+Up*(H*.5)+Fwd*(K*W),.43,8.62,H*.53,Steel);
                            if(Cell%3==0)Facade(6,P+Up*(H*.7)+Fwd*(K*W)-Radial*8.66,.094,.094,H*.28,Neon);
                        }
                        for(double Z=5;Z<H-2;Z+=4.5){
                            auto A=P+Up*Z;
                            Facade(3,A,W+.34,8.43,.23,Steel);
                            for(int J=-3;J<=3;J++)if(Random(0.,1.)>.46){
                                auto Shade=Random(0.,1.)>.43?RGB(0xffbe74):RGB(0x8fccff);
                                auto Q=A-Radial*8.11+Fwd*(W*.251*J)+Up*1.78;
                                B[6].Face(Q-Fwd*(W*.09),Q+Fwd*(W*.09),Q+Fwd*(W*.09)+Up*1.18,Q-Fwd*(W*.09)+Up*1.18,Shade*float(Random(.09,.54)));
                            }
                        }
                        if(Cell%5==0){
                            auto Q=P-Radial*9.+Up*H*.53;
                            Facade(3,Q,W*.51,.68,H*.19,Ink);
                            for(int K=-3;K<=3;K++){
                                auto Dot=Q-Radial*.75+Up*(K*H*.041);
                                Beam(6,Dot-Fwd*(W*.34),Dot+Fwd*(W*.34)+Up*.83,.28,.28,Neon,4);
                            }
                        }
                    }else{
                        Beam(3,P-Up*6.,P+Up*H,W,W*.57,Steel,14);
                        for(int K=0;K<6;K++){
                            double R=W*(1.16-K*.08);
                            auto A=P+Up*H*(K*.157);
                            Beam(3,A,A+Up*(.103*H),R,R*.92,Wall,10);
                            Beam(6,A+Up*(.11*H),A+Up*(.116*H),R*.85,R*.85,Neon,14);
                        }
                    }
                    Beam(3,P+Up*H,P+Up*(H+19.),.46,.17,Steel);
                    Beam(7,P+Up*(H+19.),P+Up*(H+20.),.27,.27,RGB(0xff3005),5);
                }
            }else if(Route==6&&Cell%3==1){
                auto Sand=MixColor(Stone,Road,Random(.19,.79));
                double H=Random(27.,67.);
                for(int J=0;J<5;J++)Facade(2,P+Up*(J*1.6-2.),12.-J,12.-J,1.01,Sand);
                for(int J=0;J<14;J++){
                    double R=7.-J*.216,Z=H*J/14.;
                    Facade(2,P+Up*Z,R,R,H/28.-.04,Sand*float(Random(.84,1.07)));
                    if(J%4==1)Facade(0,P+Up*Z,R+.49,R+.49,.51,RGB(0xb67a30));
                    auto Q=P+Up*Z-Radial*(R+.15);
                    for(int K:{-1,1}){
                        Facade(0,Q+Fwd*(K*R*.76),.13,.13,H/28.,RGB(0x754927));
                        Beam(0,Q+Fwd*(K*1.47),Q+Up*(K*1.1),.17,.17,RGB(0x583922),5);
                    }
                }
                Beam(0,P+Up*(H-H/28.),P+Up*(H+7.),5.69,.08,RGB(0xf0b442),4);
                for(int K:{-1,1}){
                    auto Q=P+Fwd*13.*K;
                    Beam(2,Q-Up*3.,Q+Up*17.,3.18,2.26,Sand,14);
                    Beam(0,Q+Up*16.,Q+Up*17.,3.,3.,RGB(0xcc963a),14);
                }
                Facade(2,P+Up*18.,17.,3.,1.17,Sand);
            }
        }
