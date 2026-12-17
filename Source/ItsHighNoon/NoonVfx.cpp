#include "NoonBrush.h"

namespace Noon
{
namespace Vfx
{
void Pillar(FBrush& P,double X,double T,bool Back)
{
    const double A=Ramp(T,.23,.4)*Ramp(T,1.12,.6);
    if(A<=0) return;
    const V Base(X,420);
    const double Rise=Ramp(T,.30,.51);
    const double H=272*Rise;
    const double R=91*Ramp(T,.23,.44)+24*Ramp(T,.44,1.1);
    if(Back)
    {
        P.Halo(Base,R*1.55,33,Tint(0x4333FF,.94*A));
        P.Halo(Base-V(0,H*.48),135,H*.83,Tint(0x4017DB,.97*A));
        for(int I=0;I<3;++I)
        {
            const double W=R-I*12;
            P.Ring(Base,W,W*.205,I==0?2:1.2,Tint(I==1?0x994DFF:0xA0EFFF,A));
        }
        for(int I=0;I<16;++I)
        {
            const double B=Tau*I/16+T*2;
            P.Stroke(Base+Rad(B,R-11,(R-11)*.205),Base+Rad(B,R+4,(R+4)*.205),2,Tint(0xF3F2FF,A));
        }
        return;
    }
    if(H<=0) return;
    const double W=76*A+8;
    for(double Dir : {-1.,1.})
    {
        const C Edge=Tint(0x6531FF,0),Core=Tint(0x9550FF,.84*A),Light=Tint(0xCCF9FF,.92*A);
        const V Top=Base-V(0,H),Mid=Base-V(0,H*.74);
        for(int I=0;I<2;++I)
        {
            const V D(W*Dir*(I?.42:1.),0);
            const C Inner=I?Light:Core;
            P.Fade(Base,Base+D,Mid+D,Mid,Inner,Edge,Edge,Inner);
            P.Fade(Mid,Mid+D,Top+D,Top,Inner,Edge,Edge,Edge);
        }
        for(int I=0;I<8;++I)
        {
            const double U=FMath::Frac(I*.618+T*1.8);
            const V D(Dir*(10+I*9),0);
            P.Shade(Base+D-V(3,0),Base+D+V(3,0),Base+D*1.15-V(0,H*(.45+.6*U)),
                Light,Core,Tint(0x74D8FF,A*(1-U)));
        }
    }
    P.Halo(Base,96,15,Tint(0xBEFFFF,A));
    P.Ring(Base,R,R*.205,2,Tint(0xE8FFFF,A),0,Tau*.5);
    for(int I=0;I<31;++I)
    {
        const double U=FMath::Frac(I*.73+T*1.5);
        const V Q=Base+V(FMath::Sin(I*2.4+T)*97,-H*U);
        P.Star(Q,3+7*(1-U),Tint(I%2?0xDAFFFF:0xAF98FF,A));
    }
}

// One connected pane before the break. The very same facets become moving shards.
void Glass(FBrush& P,V O,double T,bool Mirror,bool Broken,int32 Seed)
{
    const double Split=Mirror?.37:Hit;
    const double Time=Broken?FMath::Max(0.,T-Split):0;
    const double A=Ramp(T,0,.12)*(Broken?Ramp(Time,.73,.29):Ramp(T,1.06,.59));
    if(A<=0) return;
    const double S=Broken && !Mirror?1.:.52+.48*Ramp(T,0,.22)+.035*FMath::Sin(Ramp(T,0,.33)*UE_DOUBLE_PI);
    const V Center=O+V(Mirror?-16:0,Mirror?-12:-9)*S;
    const uint32 Rim=Mirror?0xF3C47A:0x65F9FF;
    const uint32 Deep=Mirror?0x302469:0x053B81;
    const uint32 GlassColor=Mirror?0xC6BBFF:0x8CFAFF;
    const V Shield[]={{0,-109},{39,-88},{83,-79},{82,-29},{73,18},{53,56},{30,83},
        {0,107},{-30,83},{-53,56},{-73,18},{-82,-29},{-83,-79},{-39,-88}};
    const int N=Mirror?20:UE_ARRAY_COUNT(Shield);
    const auto Boundary=[&](int I){return O+(Mirror?Rad(-Tau/4+Tau*I/N,97,132):Shield[I%N])*S;};
    FRandomStream Rand(Seed);
    V Joints[21];
    for(int I=0;I<N;++I)
        Joints[I]=FMath::Lerp(Center,Boundary(I),Rand.FRandRange(.26f,.69f))+Rad(I*7.5,9*S,7*S);
    Joints[N]=Joints[0];
    const double Crack=Mirror?Ramp(T,.12,Split):0;
    P.Halo(O,120*S,150*S,Tint(Deep,.55*A*Ramp(Time,.2,0)));
    int Index=0;
    const auto Facet=[&](V B,V D,V E,bool Outer)
    {
        const V Mid=(B+D+E)/3.;
        const V Direction=(Mid-Center).GetSafeNormal();
        const double Speed=Rand.FRandRange(72,210);
        const double Spin=Rand.FRandRange(-5,5)*Time;
        const V Shift=Direction*(Speed*Time)+V(0,214*Time*Time-40*Time);
        const auto Move=[&](V Q)
        {
            const V Delta=(Q-Mid)*(1-.64*Ramp(Time,.04,.67));
            return Mid+Shift+V(Delta.X*FMath::Cos(Spin)-Delta.Y*FMath::Sin(Spin),
                Delta.X*FMath::Sin(Spin)+Delta.Y*FMath::Cos(Spin));
        };
        const auto Surface=[&](V Q)
        {
            const double Glint=FMath::Max(0.,1-FMath::Abs((Q.X-O.X)+.48*(Q.Y-O.Y)-500*T+120)/40);
            const double Light=.3+.18*FMath::Sin(Index*4.2)+.35*Glint;
            C Col=FMath::Lerp(Color(Deep),Color(GlassColor),float(Light));
            Col.A=A*(Time>0?.77:(Mirror?.58:.4));
            return Col;
        };
        const V B1=Move(B), D1=Move(D), E1=Move(E);
        P.Shade(B1,D1,E1,Surface(B),Surface(D),Surface(E));
        if(Outer)
        {
            P.Stroke(D1,E1,6,Tint(Deep,A));
            P.Stroke(D1,E1,3,Tint(Rim,A));
        }
        if(Time>0)
        {
            P.Stroke(B1,D1,1.55,Tint(0xE7FFFF,A));
            P.Stroke(B1,E1,.95,Tint(GlassColor,A));
            if(Index%3==0) P.Star(D1,7,Tint(0xFFFFFF,A));
        }
        ++Index;
    };
    for(int I=0;I<N;++I)
    {
        const V B=Boundary(I),D=Boundary(I+1);
        Facet(Center,Joints[I],Joints[I+1],false);
        Facet(Joints[I],B,D,true);
        Facet(Joints[I],D,Joints[I+1],false);
    }
    if(Time==0)
    {
        if(Mirror)
        {
            P.Ring(O,91*S,125*S,1.5,Tint(0xFFF8D7,A));
            P.Ring(O,100*S,135*S,1,Tint(Rim,A));
            for(int I=0;I<8;++I)
            {
                const V Jewel=O+Rad(Tau*I/8,98*S,133*S);
                P.Oval(Jewel.X,Jewel.Y,6,6,Tint(Deep,A),6);
                P.Star(Jewel,11,Tint(0xFFF7BC,A));
            }
            P.Ring(O,83*S,116*S,4,Tint(0xF4FBFF,A*.8),3.54,.86);
            P.Ring(O,80*S,116*S,2,Tint(GlassColor,A),.29,.88);
            for(int I=0;I<N;++I)
            {
                const double K=Ramp(Crack,(I%3)*.13,.77+(I%4)*.07);
                if(K<=0) continue;
                const auto Fracture=[&](V B,V D,double Length)
                {
                    const V End=FMath::Lerp(B,D,Length);
                    P.Stroke(B,End,3.3,Tint(0x180E45,A));
                    P.Stroke(B+V(1,0),End+V(1,0),1.4,Tint(0xDEFFFF,A));
                };
                Fracture(Center,Joints[I],Ramp(K,0,.53));
                if(K>.53)
                {
                    Fracture(Joints[I],Boundary(I),Ramp(K,.53,1));
                    if(I%2) Fracture(Joints[I],Joints[I+1],Ramp(K,.55,1));
                }
            }
        }
        else
        {
            for(int I=0;I<N;++I)
                P.Stroke(FMath::Lerp(O,Boundary(I),.89),FMath::Lerp(O,Boundary(I+1),.89),2,Tint(0xCAFFFF,A));
            P.Ring(O,30*S,30*S,2,Tint(Rim,A));
            P.Star(O,50*S,Tint(0xE6FFFF,A));
            for(int I=0;I<8;++I)
                P.Star(O+Rad(Tau*I/8+T*.6,101*S,116*S),9,Tint(Rim,A));
        }
    }
    if(Crack>0 || Time>0)
    {
        const double Flash=A*Ramp(Time,.24,0)*(Mirror?Crack:1.);
        P.Halo(Center,82,78,Tint(0xEEFFFF,Flash));
        P.Star(Center,56,Tint(0xFFFFFF,Flash));
    }
}

void Words(FBrush& P,V O,double T,int32 Seed,bool Left)
{
    static const TCHAR* const Latin[]={TEXT("Meditatio"),TEXT("Omen"),TEXT("Notae"),
        TEXT("Quies"),TEXT("Acta"),TEXT("Recordatio")};
    // Random order and jitter in disjoint bands. Rebuild from the same seed every frame.
    FRandomStream R(Seed);
    int OrderIds[]={0,1,2,3,4,5};
    for(int I=5;I>0;--I) Swap(OrderIds[I],OrderIds[R.RandRange(0,I)]);
    FSlateFontInfo Font=GEngine->GetLargeFont()->GetLegacySlateFontInfo();
    Font.Size=FMath::Max(1,FMath::RoundToInt(13.5f*P.View.Scale));
    for(int I=0;I<6;++I)
    {
        const double Side=(I%2?1:-1)*(Left?1:-1);
        const double Age=T-.026*I;
        const double A=Ramp(Age,0,.27)*Ramp(Age,1.09,.48);
        const V Q=O+V(Side*(I%2?47:128)+R.FRandRange(-7,7),-89+I/2*94+(I%2?16:-9)
            +R.FRandRange(-11,11)+14-28*Age);
        if(A<=0) continue;
        const double W=FCString::Strlen(Latin[OrderIds[I]])*5.1+13;
        P.Halo(Q,W+34,37,Tint(0x291059,A));
        P.Halo(Q,W+18,26,Tint(0x2B1158,A));
        P.Halo(Q,W+14,20,Tint(0x240E42,A));
        const C Gold=Tint(0xFFF0A6,A);
        for(double D : {-1.,1.})
        {
            const V Tip=Q+V(W*D,0);
            P.Star(Tip,7+2*FMath::Sin(T*12+I),Gold);
            P.Star(Tip+V(D*7,-10-12*Age),3,Tint(0xCEBCFF,A));
            P.Ring(Q,W,15,1,Tint(0xEDCCFF,.67*A),D>0?.15:Tau*.5+.15,1.9);
        }
        P.Flush();
        FCanvasTextItem Item(P.Screen(Q),FText::FromString(Latin[OrderIds[I]]),Font,Tint(0xFFF7D4,A));
        Item.bCentreX=Item.bCentreY=true;
        P.View.Canvas->DrawItem(Item);
    }
}
}

FPose CombatPose(const FMatch& Game,bool Left)
{
    using namespace Vfx;
    FPose Pose;
    if(Game.Stage!=EStage::Playback || Game.Elapsed<0) return Pose;
    const double T=Game.Elapsed;
    if(Game.Current(Left).Strikes() && T<.31)
        Pose.Offset=5*FMath::Sin(T*Tau*6.5)*Ramp(T,.31,.17);
    const auto Impact=(Left?Game.Player():Game.Bot()).Impact;
    if(Game.bApplied && Impact!=EImpact::None)
    {
        const double D=T-Hit;
        const bool Block=Impact==EImpact::Guarded;
        const double Amplitude=Ramp(D,.62,.05);
        Pose.Offset=(Left?-1:1)*(Block?5:19)*FMath::Sin(D*Tau*6.6)*Amplitude;
        if(!Block) Pose.Flash=Amplitude*(.06+.88*FMath::Square(FMath::Cos(D*Tau*2.45)));
    }
    return Pose;
}

void FStageView::DrawCombat(const FMatch& Game,bool Behind) const
{
    if(Game.Elapsed<0 || Game.Elapsed>=FMatch::BeatSeconds) return;
    using namespace Vfx;
    FBrush P(*this);
    const double T=Game.Elapsed;
    for(bool Left : {true,false})
    {
        const FAction A=Game.Current(Left);
        const FCharacter& Side=Left?Game.Player():Game.Bot();
        const double X=Left?265:935;
        const int32 Seed=Game.VisualSeed^(Game.Round<<16)^(Game.Beat*1973)^(Left?47:193);
        const V O(X+CombatPose(Game,Left).Offset,293);
        if((Left?Game.Bot():Game.Player()).Hero==EHero::Witch && Game.Current(!Left).Strikes())
            Pillar(P,X,T,Behind);
        if(Behind) continue;
        if(!A.Cancelled)
        {
            switch(A.Id)
            {
                case ECard::Awake: case ECard::Rem: case ECard::Lucid: case ECard::WakeUp:
                    Glass(P,O,T,true,true,Seed);
                    break;
                default: break;
            }
        }
        const bool Breaking=Game.bApplied && Side.Impact==EImpact::Guarded;
        const bool Stored=Side.Shield>0 && !Game.bApplied && Game.Current(!Left).Strikes() && T>.24;
        if(A.Guard()>0 || Breaking || Stored)
            Glass(P,O,Stored && !A.Guard()?T-.24:T,false,Breaking,Seed^173);
    }
    if(!P.Tris.IsEmpty()) P.Flush();
    if(Behind) return;
    for(bool Left : {true,false})
    {
        const auto A=Game.Current(Left);
        if(A.Cancelled) continue;
        switch(A.Id)
        {
            case ECard::Meditation: case ECard::Omen: case ECard::Notes:
            case ECard::Nap: case ECard::Record: case ECard::Echo:
                Words(P,V(Left?265:935,293),T,Game.VisualSeed^(Game.Round<<16)^(Game.Beat*1973)^(Left?47:193),Left);
                break;
            default: break;
        }
    }
}

void FStageView::DrawAwakening(float Openness,float MistTime) const
{
    using namespace Vfx;
    // Use actual viewport bounds, including the margins on non-16:9 screens.
    const FStageView Screen{Canvas,0,0,1};
    FBrush P(Screen);
    const double W=Canvas->SizeX,H=Canvas->SizeY;
    const double T=Openness;
    if(T<1)
    {
        const double Open=Ramp(T,.075,.48)*.47-.19*Ramp(T,.48,.57)+.92*Ramp(T,.57,1.);
        const double Feather=H*(.021+.05*Open);
        const C Black=C::Black,Clear(0,0,0,0);
        for(double Sign : {-1.,1.})
        {
            const auto Lid=[&](double U)
            {
                const double Arc=1-FMath::Square(2*U-1);
                const double Wide=FMath::Lerp(Arc,1.,Ramp(T,.64,.95));
                return V(U*W,H*.5+Sign*(H*Open*(Sign>0?.47:.56)*Wide-Feather));
            };
            for(int I=0;I<144;++I)
            {
                const V B=Lid(I/144.),D=Lid((I+1)/144.),F(0,-Sign*Feather);
                const double Y=Sign<0?-H:2*H;
                P.Quad(B,D,V(D.X,Y),V(B.X,Y),Black);
                P.Fade(B,D,D+F,B+F,Black,Black,Clear,Clear);
            }
        }
        P.Band(0,0,W,H,Tint(0xD9F4FF,.22*Ramp(T,.21,.51)*Ramp(T,1,.59)));
    }
    else
    {
        const double M=MistTime;
        const double A=Ramp(M,0,.46)*(.78+.22*FMath::Sin(2.3*M));
        for(int Edge=0;Edge<4;++Edge)
        {
            const bool Horizontal=Edge%2==0;
            const double Length=Horizontal?W:H;
            for(int Layer=0;Layer<3;++Layer)
            {
                const auto Sample=[&](int Index,V& Base,V& End,C& Col)
                {
                    const double U=Index/96.;
                    const double Phase=U*Tau+Edge*5.36+Layer*2.35;
                    const double Swirl=FMath::Sin(Phase*3+.84*M)+.48*FMath::Sin(Phase*7-1.21*M)
                        +.28*FMath::Cos(Phase*13+M*1.41)+.13*FMath::Cos(Phase*19-M);
                    const double Width=Scale*(Layer==0?66:Layer==1?40:19)*(1+.29*Swirl);
                    Base=Horizontal?V(U*Length,Edge==0?0:H):V(Edge==1?W:0,U*Length);
                    End=Base+(Horizontal?V(0,Edge==0?Width:-Width):V(Edge==1?-Width:Width,0));
                    Col=Tint(0xF1F9FF,A*(.22+.075*Swirl));
                };
                V B,D;
                C C0;
                Sample(0,B,D,C0);
                for(int I=1;I<=96;++I)
                {
                    V B1,D1;
                    C C1;
                    Sample(I,B1,D1,C1);
                    P.Fade(B,B1,D1,D,C0,C1,C(1,1,1,0),C(1,1,1,0));
                    B=B1;D=D1;C0=C1;
                }
            }
            // A second, slower field of wisps drifts along the rim.
            for(int I=0;I<42;++I)
            {
                const double Phase=Edge*9+I*3.71;
                const double U=(I+.8*FMath::Sin(M*.5+Phase))/41.;
                const double Drift=Scale*(18+14*FMath::Sin(Phase*3+M*.83));
                const V Q=Horizontal?V(U*W,Edge==0?Drift:H-Drift):V(Edge==1?W-Drift:Drift,U*H);
                const double R=Scale*(19+9*FMath::Cos(Phase+M*.43));
                P.Halo(Q,Horizontal?R*2.7:R,Horizontal?R:R*2.7,
                    Tint(0xFFFFFF,A*(.085+.06*FMath::Sin(M*1.31+Phase))));
            }
        }
    }
    if(!P.Tris.IsEmpty()) P.Flush();
}
}
