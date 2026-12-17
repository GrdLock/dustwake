            // Distance along the divider, continuous across the 300 m mesh boundaries.
            int Station=FMath::RoundToInt(S-V.Fork);
            if(Station>=-95&&Station<650){
                FVector Right=Pos(S,1,0)-Pos(S,0,0),Forward=Right^Up;
                auto Rail=[&](int M,FVector A,FVector D,double R,FLinearColor Tint){Beam(M,A,D,R,R,Tint,8);};
                auto PanelAt=[&](int M,FVector Location,double Length,double HalfWidth,double Height,FLinearColor Tint){
                    B[M].Box(Location,Forward*Length,Right*HalfWidth,Up*Height,Tint);
                };
                // Backlit exit arrows point to BOTH usable routes.
                if(Station==-95||Station==60){
                    for(int Dir:{-1,1}){
                        double Dist=Station<0?W-6.:Island(S)+3.4;
                        auto CentreSign=Pos(S,Dir*Dist,Station<0?9.4:7.6);
                        auto Foot=Station<0?Pos(S,Dir*(W+.4),-.7):Pos(S,Dir*(Island(S)-3.2),-.7);
                        Rail(3,Foot,Foot+Up*10.8,.42,Ink);
                        Rail(3,Foot+Up*9.,CentreSign,.48,Steel);
                        PanelAt(0,CentreSign,.42,4.9,2.6,Steel);
                        PanelAt(3,CentreSign-Forward*.44,.14,4.76,2.46,Ink);
                        for(int K=-1;K<=1;K++){
                            FVector Tip=CentreSign-Forward*.81+Right*(Dir*(K*2.6+.84));
                            for(int Sign:{-1,1})Rail(6,Tip,Tip-Right*(Dir*1.8)+Up*(Sign*1.85),.255,K?Glow:White);
                        }
                    }
                }
                if(Station>=130&&Station<510){
                    int Bay=(Station-130)/5;
                    double Wall=Island(S)-2.7,EndWall=Island(T)-2.7;
                    auto Span=[&](double U,double Frac,double Z){
                        return Pos(U,-FMath::Lerp(Island(U)-3.,Edge(U)+4.,Frac),Z);
                    };
                    auto Roof=[&](int M,double A,double D,double H0,double H1,FLinearColor Tint){
                        B[M].Face(Span(S,A,H0),Span(T,A,H0),Span(T,D,H1),Span(S,D,H1),Tint);
                        B[M].Face(Span(S,D,H1+.26),Span(T,D,H1+.26),Span(T,A,H0+.26),Span(S,A,H0+.26),Tint*.78f);
                    };
                    auto Ridge=[&](double A,double H0,double D,double H1,double R,FLinearColor Tint){
                        Rail(3,Span(S,A,H0),Span(S,D,H1),R,Tint);
                    };
                    for(int Dir:{-1,1}){
                        FVector Face=Pos(S,Dir*(Wall+.24),0),Far=Pos(T,Dir*(EndWall+.24),0);
                        if(Route==4||Route==7){
                            // Slanted clusters with fine veins and a second layer beneath the lip.
                            for(int K=0;K<3;K++){
                                auto Base=FMath::Lerp(Face,Far,K/3.);
                                double H=11.8+2.5*sin(Bay*.91+K*17.)+1.7*cos(.29*Bay+Dir);
                                auto Point=Base+Up*H+Right*(Dir*(1.6+sin(Bay+K)))-Forward*1.8;
                                Beam(2,Base-Up*2.,Point,1.16,.63,Stone*float(.9+.24*sin(Bay+K)),6);
                                Beam(0,Point,Point+Up*(2.3+cos(Bay)),.65,.03,Route==4?White:Stone,6);
                                if((Bay+K)%4==0)Rail(6,Base+Right*Dir*1.15+Up*2.1,Point+Right*Dir*.64,.076,Glow*.52f);
                            }
                        }else if(Route==6||Route==2){
                            bool Timber=Route==2;
                            auto Wood=RGB(Timber?0x744123:0xc38549);
                            for(double H:{2.,10.5,12.6})Rail(2,Face+Up*H,Far+Up*H,.41,Wood);
                            if(Bay%2==0){
                                Beam(2,Face-Up,Face+Up*13.,1.24,.92,Wood,Timber?6:16);
                                for(double H:{1.,9.7,11.6})PanelAt(0,Face+Up*H,1.32,1.34,.32,Timber?Steel:RGB(0xd6a045));
                                PanelAt(6,Face+Up*6.+Right*(Dir*1.15),.19,.13,1.72,Glow);
                            }
                            if(Timber)Rail(2,Face+Up*(Bay%2?10.:2.),Far+Up*(Bay%2?2.:10.),.5,Wood);
                            else for(int K:{-1,1})for(int J:{-1,1}){
                                auto Mid=Face+Right*(Dir*.57)+Forward*2.45+Up*6.2;
                                Rail(0,Mid+Up*(K*2.68),Mid+Forward*(J*1.58),.24,RGB(0xe0a653));
                            }
                        }else{
                            auto Shell=MixColor(Stone,Steel,.33+.21*sin(Bay*.42));
                            auto Tint=Route==3?RGB(0xff7c1e):Route==5?RGB(0x62caff):Glow;
                            for(double H:{2.3,9.2,11.7})Rail(3,Face+Up*H,Far+Up*H,.43,Steel);
                            if(Bay%2==0)PanelAt(0,Face+Up*6.,.44,.76,6.4,Shell);
                            if(Route==3||Route==8){
                                for(double H:{4.,5.7,7.4}){
                                    auto D=Right*(Dir*.82)+Up*H;
                                    Rail(3,Face+D,Far+D,.72,H==5.7?RGB(0x974025):Steel);
                                    if(Bay%2==0)Rail(0,Face+D,Face+D+Forward*.38,.85,White);
                                }
                            }else{
                                for(int J=0;J<3;J++){
                                    FVector Offset=Up*(3.6+1.78*J)+Right*(Dir*.49);
                                    Rail(3,Face+Offset,Far+Offset,.77,Ink);
                                    if((Bay*13+J*7)%11<7)
                                        Rail(6,Face+Offset+Right*Dir*.82+Forward*.77,Far+Offset+Right*Dir*.82-Forward*.36,.21,(J==1?Tint:Glow)*.53f);
                                }
                            }
                            if(Bay%4==0)PanelAt(6,Face+Up*10.2+Right*Dir*.84,.26,.23,1.46,Tint);
                        }
                    }
                    if(Route==4||Route==7||Route==6||Route==9){
                        const bool Natural=Route==4||Route==7;
                        auto H=[&](int K,int I){
                            return 8.8+sin(UE_DOUBLE_PI*I/12.)*(Route==6?12.:8.)+(Natural?1.26*sin(.44*K+I*7.)+.65*sin(K*1.87-I):0.);
                        };
                        for(int I=0;I<12;I++){
                            double A=I/12.,D=(I+1)/12.;
                            auto P0=Span(S,A,H(Bay,I)),P1=Span(S,D,H(Bay,I+1));
                            if(Route!=9||Bay%4<2)
                                B[Route==9?3:2].Face(P0,Span(T,A,H(Bay+1,I)),Span(T,D,H(Bay+1,I+1)),P1,Stone);
                            if(!Natural&&Bay%4==0){
                                Rail(0,P0,P1,.72,Route==6?Road:Steel);
                                Rail(6,P0-Up*.68,P1-Up*.68,.143,Glow);
                            }
                            if(Natural&&(I+Bay*3)%7==0&&I>=2&&I<=10){
                                auto Tip=P0-Up*(1.5+.94*cos(I*Bay))+Right*.41;
                                Beam(2,P0+Up*.53,Tip,.76,.02,Route==4?White:Stone,6);
                                if(Route==7)Beam(6,Tip+Up*.51,Tip-Up*.2,.23,.03,Glow,6);
                            }
                        }
                    }else{
                        bool Timber=Route==2;
                        double Height=Route==8?16.:14.;
                        auto Truss=Timber?RGB(0x845334):Steel;
                        if(Route==1){
                            for(int K=0;K<5;K++){
                                Roof(0,K*.2,K*.2+.175,13.,14.4,RGB(0x263f61));
                                Rail(3,Span(S,K*.2,13.),Span(T,K*.2,13.),.25,White);
                            }
                        }else if(Route==3||Route==5||Bay%4<2){
                            Roof(Timber?2:3,0,1,Height,Height,Timber?Truss:Ink);
                        }
                        if(Bay%3==0){
                            Ridge(0,Height-.45,1,Height-.45,.51,Truss);
                            Ridge(0,7.,.31,Height-.45,.51,Truss);
                            Ridge(1,7.,.69,Height-.45,.51,Truss);
                            for(double F:{.23,.77}){
                                auto Mid=Span(S,F,Height-1.);
                                PanelAt(3,Mid,.72,2.9,.32,Ink);
                                PanelAt(6,Mid-Up*.36,.36,2.67,.1,Glow);
                            }
                        }
                        if(Route==5||Route==3)for(double F:{.31,.69}){
                            Rail(3,Span(S,F,13.),Span(T,F,13.),.58,Steel);
                            Rail(6,Span(S,F,12.4),Span(T,F,12.4),.113,Route==5?RGB(0x47ceff):Glow);
                        }
                    }
                    if(Bay%3==0)for(double F:{.01,.99}){
                        auto Support=Span(S,F,0.);
                        Rail(3,Support-Up,Support+Up*(Route==8?16.:Route==4||Route==7||Route==9||Route==6?9.:14.),.73,Route==2?RGB(0x744123):Steel);
                        PanelAt(0,Support+Up,1.,1.,.82,Ink);
                        PanelAt(6,Support+Up*2.,.84,.84,.09,Glow);
                    }
                }
            }
