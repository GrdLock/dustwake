// Harmonics of the heading have even order, so each half of the lap
// displaces the centreline by exactly the opposite of the other half.
struct FVenue {
    const TCHAR* Name;const TCHAR* Region;const TCHAR* Feature;
    int Grade; double Terms[5],Rise,Width;
    double Bore[2][2],Jump[3],Fork;
    uint32 Road,Stone,Beacon;
    double Sun,Azimuth;
};
static int Route=0;
static const FVenue Tour[]={
 {TEXT("Caldera Run"),TEXT("RED BASIN"),TEXT("Sandstone narrows  /  rock bores"),1,{0,.45,.08,-.27,-.067},0,37,{{1680,2040},{3960,4200}},{870,2450,4650},0,0xc79567,0xb86b43,0xff8245,25,57},
 {TEXT("Salt Meridian"),TEXT("WHITE FLATS"),TEXT("Wind farm  /  solar galleries"),1,{.58,.09,-.17,.05,.04},13,34,{{1180,1510},{4330,4710}},{710,2670,5190},3080,0xeadbc9,0xb49a81,0x00f9e4,49,-75},
 {TEXT("Pine Divide"),TEXT("HIGH COUNTRY"),TEXT("Fir forest  /  timber viaducts"),2,{-.51,.31,-.15,-.06,.06},52,29,{{940,1330},{3660,4230}},{460,2020,4580},2640,0x928977,0x4c6050,0xffa637,19,125},
 {TEXT("Kiln Nine"),TEXT("IRON DISTRICT"),TEXT("Slag fields  /  blast furnaces"),2,{.17,-.41,.28,.08,-.06},31,27,{{1550,2050},{3940,4510}},{960,2350,4910},2890,0x766565,0x483839,0xff4808,9,-110},
 {TEXT("Polar Rift"),TEXT("SOUTH ICE"),TEXT("Crystal spires  /  blue ice caves"),3,{.45,.36,-.16,.14,-.105},39,26,{{1030,1710},{4060,4730}},{600,2270,5340},3060,0xc4deee,0x83b4d3,0x257eff,31,30},
 {TEXT("Signal Heights"),TEXT("OLD CAPITAL"),TEXT("Neon skyline  /  metro tunnels"),3,{-.23,-.4,-.24,.21,.085},26,24,{{790,1340},{3770,4350}},{430,1670,4930},2210,0x586076,0x36375a,0xff327c,4,150},
 {TEXT("Saffron Gate"),TEXT("SUN KINGDOM"),TEXT("Monoliths  /  vaulted temples"),4,{.23,.14,.32,-.31,.13},53,23,{{1440,1910},{4230,4770}},{670,2280,5310},2790,0xe0a25c,0xb56934,0xffce49,14,-31},
 {TEXT("Spore Hollow"),TEXT("VIOLET VALE"),TEXT("Glow caps  /  basalt caverns"),4,{-.54,.15,.33,-.17,.19},41,22,{{890,1610},{3830,4690}},{490,2010,5100},2660,0x776684,0x604d69,0xc34dff,6,-80},
 {TEXT("Breakwater"),TEXT("TYPHOON COAST"),TEXT("Sea bridges  /  wave shelters"),5,{.28,-.47,.13,.24,-.23},24,21,{{1230,1740},{4110,4630}},{700,2100,5210},2940,0x697683,0x526372,0x00d6ff,26,98},
 {TEXT("Helix Core"),TEXT("ORBITAL ARRAY"),TEXT("Reactor hoops  /  launch tubes"),5,{-.17,.35,-.305,.25,-.26},49,20,{{1030,1680},{3740,4550}},{540,1950,5100},2550,0x515970,0x383b52,0x34ff9d,3,-160}
};
double Heading(int Id,double S){
    double A=2*UE_DOUBLE_PI*S/L,V=A;
    for(int J=0;J<5;J++)V+=Tour[Id].Terms[J]*sin((2+J*2)*A);
    return V;
}
double Angle(double S){return Heading(Route,S);}
double ForkRatio(double S){
    if(!Route)return 0;
    double D=Wrap(S)-Tour[Route].Fork;
    return Tween(D/145.)*Tween((650.-D)/160.);
}
double Island(double S){return FMath::Max(0.,ForkRatio(S)*20.-.15);}
int Bore(double S){
    for(int I=0;I<2;I++)if(S>=Tour[Route].Bore[I][0]&&S<=Tour[Route].Bore[I][1])return I+1;
    return 0;
}
FLinearColor RGB(uint32 C){return FLinearColor::FromSRGBColor(FColor(C>>16,(C>>8)&255,C&255));}
static const TCHAR* CraftNames[]={TEXT("Kestrel GT"),TEXT("Vector S"),TEXT("Vesper XR"),TEXT("Solstice"),TEXT("Mako R"),TEXT("Comet RS")};
static const TCHAR* Pilots[]={TEXT("YOU"),TEXT("VEGA"),TEXT("RUNE"),TEXT("NOVA"),TEXT("ORI"),TEXT("TAL")};
static const TCHAR* Palettes[]={TEXT("Factory"),TEXT("Vermilion"),TEXT("Lagoon"),TEXT("Ultraviolet"),TEXT("Porcelain"),TEXT("Graphite"),TEXT("Sunburst"),TEXT("Lime")};
static const uint32 Swatch[]={0,0xf33915,0x0fc9d4,0x8753ed,0xfff8df,0x354655,0xffb219,0x8ddb32};
static const int PaceBonus[]={0,-3,3,1,4,-2},TurnBonus[]={0,5,-2,2,-4,3},JetBonus[]={0,3,-1,-3,1,5};
static const int ScoreTable[]={12,9,7,5,3,1};
static const TCHAR* Tasks[]={TEXT("Accelerate"),TEXT("Brake"),TEXT("Steer left"),TEXT("Steer right"),TEXT("Boost"),TEXT("Restart race"),TEXT("Pause"),TEXT("Mute sound"),TEXT("Toggle music")};
static const TCHAR* Bindings[]={TEXT("W"),TEXT("S"),TEXT("A"),TEXT("D"),TEXT("SpaceBar"),TEXT("R"),TEXT("P"),TEXT("M"),TEXT("N"),TEXT("B"),TEXT("C"),TEXT("E"),TEXT("F"),TEXT("G"),TEXT("H"),TEXT("I"),TEXT("J"),TEXT("K"),TEXT("L"),TEXT("O"),TEXT("Q"),TEXT("T"),TEXT("U"),TEXT("V"),TEXT("X"),TEXT("Y"),TEXT("Z"),TEXT("Tab"),TEXT("LeftControl"),TEXT("RightShift"),TEXT("RightControl"),TEXT("One"),TEXT("Two"),TEXT("Three"),TEXT("Four"),TEXT("Five"),TEXT("Six"),TEXT("Seven"),TEXT("Eight"),TEXT("Nine"),TEXT("Zero")};
FKey KeyFor(int Index){return FKey(FName(Bindings[Index]));}
