        // The same continuous world-space distortion runs across every section.
        // Don't restart texture coordinates at a split, the centre or a section join.
        auto Projection=[](const FVector& P,double Tile){
            double U=P.X+2.6*sin(.045*P.Y+.022*P.X)+.54*sin(.142*P.Y-.05*P.X);
            double W=P.Y+2.1*sin(.056*P.X-.019*P.Y)+.46*cos(.13*P.X+.074*P.Y);
            return FVector2D(.79*U+.613*W,.79*W-.613*U)/Tile;
        };
        auto Noise=[](double X,double Y){return double(FMath::PerlinNoise2D(FVector2D(X,Y)));};
        auto MixColor=[](FLinearColor A,FLinearColor D,double T){return A+(D-A)*float(FMath::Clamp(T,0.,1.));};
        using Sample=FRouteBatch::FSample;
        B[Tech?3:1].Grid(150,36,false,false,[&](double F,double Lateral){
            double U=Block+300.*F,Width=Edge(U)+4.,X=(Lateral*2.-1.)*Width;
            auto P=Pos(U,X,0.);
            double Macro=Noise(P.X*.021,P.Y*.021),Grain=Noise(P.X*.128,P.Y*.105);
            double T=FMath::Abs(X)/Width;
            double Wake=FMath::Square(sin(.27*X+.32*Macro+.013*U));
            double Shade=(1.-.25*Tween((T-.73)*4.))*(1.+Macro*.26+Grain*.14-.088*Wake);
            if(!Tech)P.Z-=(.038+.047*Grain+.03*Macro)*Tween((1.-T)*8.);
            auto Tint=Road*float(Shade);
            if(Route==4)Tint=MixColor(Tint,RGB(0x648faa),.28-.4*Macro+.24*Grain);
            if(Route==2)Tint=MixColor(Tint,RGB(0x514830),.7*Tween((T-.64)*3.)+.22*Macro);
            if(Tech)Tint=MixColor(Tint,Steel,.33*Wake+.17*Grain);
            return Sample{P,Projection(P,Tech?6.8:13.3),Tint};
        });
        for(int Side:{-1,1}){
            // Beach, broken shale, forest floor and dune aprons.
            B[OpenSea?5:Tech?3:Route==1||Route==6?1:2].Grid(120,29,Side<0,false,[&](double F,double T){
                double U=Block+300.*F;
                double D=103.*T*T+13.*T,X=Side*(Edge(U)+4.+D);
                auto P=Pos(U,X,0.);
                double A=Noise(P.X*.015,P.Y*.015),M=Noise(P.X*.056,P.Y*.056),R=Noise(P.X*.22,P.Y*.22);
                double H=Tween(D/42.)*(8.+A*15.+M*4.5)+Tween(D/9.)*(.53+1.55*M+.52*R);
                if(Route==1)H*=.18;
                if(Tech)H=-3.+M*.56;
                P.Z+=D==0?0.:H-.15;
                auto Tint=MixColor(Stone,Road,.24+.39*M+.25*R+.16*A);
                if(Route==2)Tint=MixColor(RGB(0x34472c),RGB(0x9f9a55),.34+A*.65+.29*M);
                if(Route==4)Tint=MixColor(Tint,RGB(0xd8e5ec),.46+.53*A);
                if(OpenSea){
                    P.Z=-4.+.71*A+.44*M+.17*R;
                    Tint=MixColor(RGB(0x06445a),RGB(0x439689),.4+M*.4+A*.43);
                }
                return Sample{P,Projection(P,15.),Tint*float(.9+.19*R+.15*M)};
            });
        }
        // Road inlays, shoulder panels, scuppers and recessed centre bolts.
        for(double U=Block;U<Block+300;U+=10.)for(int Side:{-1,1}){
            double A=Side*(Edge(U+1.)+2.65),D=Side*(Edge(U+9.)+2.65);
            if(Tech){
                Strip(0,U+1,U+9,A-Side*1.9,D-Side*1.9,.065,.74,Ink);
                for(int I=0;I<6;I++){
                    double J=U+1.5+I*1.3,X=Side*(Edge(J)+.8);
                    Strip(3,J,J+.38,X,X,.088,.62,Steel);
                }
                if(Side>0)Strip(0,U,U+.086,0,0,.047,Edge(U)+3.4,Ink);
                Strip(0,U,U+10,Side*9,Side*9,.038,.073,Ink);
                if(int(U)%40==0)Strip(6,U,U+5,Side*9,Side*9,.055,.033,Glow*.36f);
            }else if(int(U)%30==0){
                for(int I=0;I<6;I++){
                    double J=U+I*1.35,X=Side*(Edge(J)+1.);
                    Strip(0,J,J+.47,X,X+.26*Side,.054,.86,I%2?White:Ink);
                }
            }
        }
        const double Tau=2.*UE_DOUBLE_PI;
        auto Rock=[&](FVector P,double RX,double RY,double H,FLinearColor C,int Seg,int Rows,int Type){
            // Broad ridges, scalloped walls, horizontal bedding and local fracturing.
            double Seed=Random(0.,Tau),Tilt=Random(-.23,.23),Pitch=Random(-.09,.09);
            bool Big=Rows>=12;
            B[2].Grid(Seg,Rows,false,true,[&](double F,double T){
                double A=Tau*F,U=cos(A),W=sin(A);
                double Rib=.105*sin(3*A+Seed)+.084*cos(6*A-2*Seed)+.065*sin(11*A+Seed+T*.93);
                double Chips=Noise(Seed*8+3.82*U+T*.87,3.82*W+T*4.36);
                double Stratum=sin(T*39.+Seed+.56*U)+.49*cos(T*75.+Seed+W);
                double Wall=1.04-.44*T+.09*cos(T*10+Seed)+.042*Stratum;
                if(Type==1)Wall=1.02-.78*T+.065*sin(T*14+Seed);
                if(Type==2)Wall=1.04-.28*T-.09*floor(T*3.)+.054*Stratum;
                double R=(Big?Wall:1.03-.47*T)*(1.+Rib+.129*Chips);
                R*=1.-.995*Tween((T-(Big?.89:.54))/(Big?.11:.46));
                double Z=T+(.047*Chips+.043*Rib)*Tween(T*3.)*(1.-Tween((T-.85)/.15));
                FVector Vtx=P+FVector((R*U+Tilt*T)*RX,(R*W+Pitch*T)*RY,Z*H);
                double Layer=.91+.13*sin(Z*17.+Seed)+.066*Stratum+.1*Chips+.23*Rib;
                FLinearColor Tone=C*float(Layer*(.63+.37*Tween(T*3.)));
                if(Route==4||Route==2)Tone=MixColor(Tone,RGB(Route==4?0xe0f1fc:0xe9e6dc),Tween((T+.27*Chips+.11*Rib-(Route==4?.57:.78))*10.));
                return Sample{Vtx,FVector2D(F*Tau*(RX+RY)*.5+3.*Rib+Seed,Vtx.Z+.061*Vtx.X+.93*Chips)/(Big?13.8:5.8),Tone};
            });
        };
        auto Clear=[&](FVector P,double Margin){
            for(int J=0;J<6000;J+=12){
                double D=FVector::DistSquared2D(P,Path[J]);
                if(D<FMath::Square(Margin+68.)&&D<FMath::Square(Margin+Edge(J)+6.))return false;
            }
            return true;
        };
        if(!OpenSea&&Route!=5&&Route!=9)for(int Side:{-1,1}){
            for(int I=0;I<6;I++){
                double S=Block+I*50.+Random(2.,48.);
                auto P=Pos(S,(Edge(S)+Random(85,147))*Side,-33.);
                double W=Random(35.,64.);
                if(!Clear(P,W*1.31))continue;
                double Peak=Random(55.,147.)+(1.+sin(S*.007+Side))*38.;
                if(Route==1)Peak*=.48;
                if(Route==3)Peak*=.62;
                auto Tint=Stone*float(Random(.68,1.1));
                Rock(P,W,W*Random(.64,1.),Peak,Tint,42,24,Route==2||Route==4?1:Route==6?2:0);
                for(int J=0;J<2;J++){
                    auto Toe=P+FVector(Random(-.57,.57)*W,Random(-.59,.59)*W,0);
                    Rock(Toe,W*.48,W*.47,Peak*Random(.5,.94),Tint*.84f,21,16,Route==6?2:0);
                }
            }
            if(Tech)continue;
            for(int I=0;I<27;I++){
                double S=Block+Random(0.,300.);
                if(Bore(S)||S<130||S>5870)continue;
                double D=Random(7.,29.),Scale=Random(.55,3.7);
                if(Route==1)Scale*=.47;
                auto C=Stone*float(Random(.57,1.14));
                Rock(Pos(S,(Edge(S)+D+Scale)*Side,-.48*Scale),Scale,Scale*.87,Scale*Random(1.5,3.2),C,10,6,0);
                for(int J=0;J<3;J++){
                    double Size=Random(.12,.74);
                    double U=S+Random(-4.,4.);
                    Rock(Pos(U,Side*(Edge(U)+Random(3.8,8.5)),-.24*Size),Size,.78*Size,Size*1.21,C,7,4,0);
                }
            }
        }
        Upload(true,0);
        // Keep distant geography separate from near shadow cascades.
        if(Block==0){
            FVector Mid=FVector::ZeroVector;
            for(int J=0;J<6000;J+=100)Mid+=Path[J]/60.;
            double Radius=0;
            for(auto Point:Path)Radius=FMath::Max(Radius,FVector::Dist2D(Point,Mid));
            if(OpenSea){
                Mid.Z=-4.9;
                B[5].Grid(185,185,false,false,[&](double U,double W){
                    FVector P=Mid+FVector(U-.5,W-.5,0.)*5900.;
                    double R=Noise(24*U,27*W);
                    P.Z+=R*.64;
                    return Sample{P,FVector2D(U,W)*42.,MixColor(RGB(0x064757),RGB(0x2d7b88),.41+.53*R)};
                });
            }
            for(int Belt=0;Belt<2;Belt++){
                B[2].Grid(640,19,true,true,[&](double U,double T){
                    double A=Tau*U,X=cos(A),Y=sin(A);
                    double Spine=Noise(X*7+Route,Y*7+Belt*9),Crags=Noise(X*31+T,Y*31-T);
                    double N=Noise(X*87+T*3,Y*87+Belt);
                    double Peak=317+169*Belt+Spine*248+Crags*151+N*63.;
                    if(OpenSea)Peak*=.37;
                    if(Route==1)Peak*=.67;
                    double R=Radius+210+537*Belt+385*T+Spine*134.+Crags*77.+N*48.;
                    FVector P=Mid+FVector(X*R,Y*R,-153.+T*Peak);
                    auto C=MixColor(Stone,RGB(0x8594a8),.23+.3*Belt)*float(.81+.24*N+.29*Crags);
                    if((Route==2||Route==4)&&T+.23*N>.83)C=RGB(0xe1ebef);
                    return Sample{P,FVector2D(U*67.+1.71*Spine+.69*Crags,P.Z/132.+2.*Spine+.72*Crags),C};
                });
            }
            Upload(false,0);
        }
