// Dustwake stereo mixer, 48 kHz. The recordings are interleaved 16-bit PCM.
// Six one-shot channels and five continuously resampled engine voices use
// independent fractional cursors. No audio-asset imports are needed at launch.
struct FTrackAudio
{
    static constexpr int Len=6*48000;
    TArray<uint8> Fx,Song,Audition;
    bool PrintPreview=false;
    TArray<float> Echo;
    int32 Cursor=44, D=0, Count=5, LapWas=1, PhaseWas=0;
    double Pos[11]={},Rate[6]={},ClockS=0,LastPass=-5,LastRub=-5;
    double PreviousGap[6]={};
    float Strength[6]={},Bias[6]={};
    float V=0,Load=0,Jet=0,Spool=0,Room=0,Gain=0,Cut=0,Duck=0,Near=0,Pan=0,Doppler=1;
    float Chime=0,ChimeHz=0,LastJet=0,LastHit=0,PadWas=0;
    float Master=1,ScoreGain=1,Effects=1;
    bool ValidFx=false,Music=true;
    void Init(AActor* A,UAudioComponent*& Bus){
        FFileHelper::LoadFileToArray(Song,*(FPaths::ProjectContentDir()/TEXT("Circuit/Afterburn.wav")));
        ValidFx=FFileHelper::LoadFileToArray(Fx,*(FPaths::ProjectContentDir()/TEXT("Circuit/Ignition.wav")))&&Fx.Num()==44+10*Len*4;
        Echo.SetNumZeroed(34000);Pos[10]=Len*.315;
        Bus=Part<UAudioComponent>(A);
        auto* Wave=NewObject<USoundWaveProcedural>(Bus);
        Wave->SetSampleRate(48000);Wave->NumChannels=2;Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        Bus->SetSound(Wave);Bus->bAllowSpatialization=false;
        UE_LOG(LogTemp,Display,TEXT("Jet recordings loaded %d, music %d bytes"),int(ValidFx),Song.Num());
    }
    void Cue(int Id,float Volume,float Side=0.f){
        Pos[Id]=0;Rate[Id]=.972+.081*sin(ClockS*18+Id);Strength[Id]=Volume;Bias[Id]=Side;
        if(Id!=5)Duck=1.f;
        static const TCHAR* Names[]={TEXT("ignition"),TEXT("boost pad"),TEXT("hull scrape"),TEXT("heavy collision"),TEXT("landing"),TEXT("flyby")};
        UE_LOG(LogTemp,Display,TEXT("Race audio event %s"),Names[Id]);
    }
    void Render(UAudioComponent* Bus,FPilotRun* Runs,int Phase,double Remain,int Lap,double Pad,double Shake,bool Silent,bool Brake,bool Throttle){
        USoundWaveProcedural* Wave=Cast<USoundWaveProcedural>(Bus->Sound);if(!Wave)return;
        auto& P=Runs[0];float Weight=0,Side=0,Pitch=1;
        for(int I=1;I<6;I++){
            double X=Runs[I].X-P.X,Y=Runs[I].S-P.S,Speed=Runs[I].V-P.V;
            float Attenuation=float(1./(1.+X*X*.006+Y*Y*.0025));
            float Offset=FMath::Clamp(float(X*.095),-.88f,.88f);
            if(!Runs[I].End&&Attenuation>Weight){
                Weight=Attenuation;Side=Offset;
                Pitch=float(.72+.0042*Runs[I].V+I*.048-FMath::Clamp(Speed*Y*.00054,-.3,.32));
            }
            if(Phase==2&&PreviousGap[I]*Y<0&&FMath::Abs(Speed)>7&&FMath::Abs(X)<28&&ClockS-LastPass>1.65){
                LastPass=ClockS;Cue(5,.29f*Attenuation+.085f,Offset);
            }
            PreviousGap[I]=Y;
        }
        if(Phase==1&&PhaseWas!=1&&PhaseWas!=3){Count=5;LapWas=1;}
        if(Phase==0&&PhaseWas!=0)for(auto& A:Strength)A=0;
        int N=FMath::CeilToInt(Remain);
        if(Phase==1&&N<Count&&N<=3){Count=N;Chime=1;ChimeHz=590;}
        if(Phase==2&&PhaseWas==1){Chime=1;ChimeHz=1180;Cue(0,.53f);}
        if(Phase==2&&LastJet<.22&&P.Jet>=.22&&Pad<=0&&PhaseWas!=1)Cue(0,.65f);
        if(Phase==2&&Pad>PadWas+.5)Cue(1,.78f);
        if(Phase==2&&Shake>LastHit+.08){
            if(Shake>.30)Cue(3,.79f);
            else if(Shake>.17){
                Cue(2,ClockS-LastRub<.88?.19f:.43f,Side*.5f);
                LastRub=ClockS;
            }else Cue(4,.29f);
        }
        if((Lap>LapWas&&Phase==2)||(Phase==4&&PhaseWas!=4)){Chime=1;ChimeHz=880;}
        PadWas=float(Pad);LastHit=float(Shake);LastJet=float(P.Jet);LapWas=Lap;PhaseWas=Phase;
        int Frames=6144-Wave->GetAvailableAudioByteCount()/4;if(Frames<384)return;
        double S=Wrap(P.S);
        float Chamber=Bore(S)?1.f:Edge(S)<22?.45f:.11f;
        float Gas=Phase==2?float(P.V/160.):0.f;
        float Power=Phase==2?(Brake?.04f:Throttle?1.f:.13f):Phase==1?float(.18+.53*Tween(1.-Remain)):.0f;
        float Volume=Silent?0.f:Master*(Phase==3?.20f:1.f);
        TArray<int16> Out;Out.SetNumUninitialized(Frames*2);
        const int16* Bank=ValidFx?reinterpret_cast<const int16*>(Fx.GetData()+44):nullptr;
        for(int F=0;F<Frames;F++){
            ClockS+=1./48000.;
            Gain+=(Volume-Gain)*.0018f;V+=(Gas-V)*.00051f;Load+=(Power-Load)*.000229f;
            Jet+=((Phase==2?float(P.Jet):0.f)-Jet)*.00064f;
            Spool+=((V*.57f+Load*.43f+.26f*Jet)-Spool)*.000068f;
            Near+=(Weight-Near)*.00038f;Pan+=(Side-Pan)*.0003f;Doppler+=(Pitch-Doppler)*.00016f;
            Cut+=((Music?1.f:0.f)-Cut)*.00043f;Room+=(Chamber-Room)*.00039f;Duck*=.999934f;
            float Left=0,Right=0;
            if(Bank){
                auto Sample=[&](int Voice,int Source,double Step,float Level,float Balance){
                    int A=int(Pos[Voice]),B=(A+1==Len?0:A+1);
                    float T=float(Pos[Voice]-A);
                    const int16* PCM=Bank+Source*Len*2;
                    float G=Level/32768.f;
                    Left+=(PCM[A*2]*(1-T)+PCM[B*2]*T)*G*(1-Balance);
                    Right+=(PCM[A*2+1]*(1-T)+PCM[B*2+1]*T)*G*(1+Balance);
                    Pos[Voice]+=Step;if(Pos[Voice]>=Len)Pos[Voice]-=Len;
                };
                float Push=.78f*Load+.22f*V;
                Sample(6,6,.69+V*.37+Jet*.25,.037f+.34f*Push+.20f*Jet,0);
                Sample(7,7,.71+Spool*.68,.27f-.13f*Load,0);
                Sample(8,8,.84+.47*V+.12*Load+.21*Jet,.126f+.22f*Load+.126f*V,0);
                Sample(9,9,.48+Spool*1.065+.15*Jet,.135f+.205f*Push+.09f*Jet,0);
                Sample(10,6,Doppler,Near*(.058f+.21f*V),Pan);
                for(int I=0;I<6;I++)if(Strength[I]>0){
                    Sample(I,I,Rate[I],Strength[I],Bias[I]);
                    if(Pos[I]>180000)Strength[I]=0;
                }
            }
            float A=Echo[(D+34000-4589)%34000],B=Echo[(D+34000-6931)%34000];
            Echo[D]=(Left+Right)*.46f+(A+B)*.21f;D=(D+1)%34000;
            float Ping=.101f*Chime*float(sin(6.283185307*ClockS*ChimeHz));
            Chime*=.99972f;
            Left+=A*Room*.46f+Ping;Right+=B*Room*.46f+Ping;
            Left*=Effects;Right*=Effects;
            if(Song.Num()>48){
                if(Cursor+4>Song.Num())Cursor=44;
                const int16* Score=reinterpret_cast<const int16*>(Song.GetData()+Cursor);
                float Bed=ScoreGain*(Phase==0?.5f:Phase==4?.56f:.54f-.047f*Jet)*Cut*(1-.42f*Duck)/32768.f;
                Left+=Score[0]*Bed;Right+=Score[1]*Bed;Cursor+=4;
            }
            Out[F*2]=int16(32000.f*tanhf(Gain*Left*1.18f));Out[F*2+1]=int16(32000.f*tanhf(Gain*Right*1.18f));
        }
        if(PrintPreview&&Phase==2){
            Audition.Append(reinterpret_cast<const uint8*>(Out.GetData()),Out.Num()*2);
            if(Audition.Num()>=22*48000*4){
                FFileHelper::SaveArrayToFile(Audition,*(FPaths::ProjectSavedDir()/TEXT("Propulsion.pcm")));
                PrintPreview=false;Audition.Empty();
            }
        }
        Wave->QueueAudio(reinterpret_cast<uint8*>(Out.GetData()),Out.Num()*2);
        if(!Bus->IsPlaying())Bus->Play();
    }
};
