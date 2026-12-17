#include "NoonBrush.h"

namespace Noon
{
namespace Casino
{
using namespace Vfx;
constexpr uint32 Gold=0xE6AE51, Pearl=0xFFF1B6, Ink=0x170F1B, Wine=0x842135;
struct FTable : FBrush
{
    using FBrush::FBrush;
    void Type(V O,const TCHAR* Text,double Size,C Col)
    {
        if(Col.A<=.01 || Size<5) return;
        if(!Tris.IsEmpty()) Flush();
        FSlateFontInfo Font=GEngine->GetLargeFont()->GetLegacySlateFontInfo();
        Font.Size=FMath::Max(1,FMath::RoundToInt(Size*.64*View.Scale));
        FCanvasTextItem Item(Screen(O),FText::FromString(Text),Font,Col);
        Item.bCentreX=Item.bCentreY=true;
        View.Canvas->DrawItem(Item);
    }
    void Box(V O,double X,double Y,C Col)
    {
        const double B=FMath::Min(6.,FMath::Min(X,Y)*.28);
        Band(O.X-X+B,O.Y-Y,2*(X-B),2*Y,Col);
        for(double D:{-1.,1.})
        {
            const V L=O+V(D*(X-B),0),R=O+V(D*X,0);
            Quad(L-V(0,Y),R-V(0,Y-B),R+V(0,Y-B),L+V(0,Y),Col);
        }
    }
    void Disc(V O,double R,C Col,int N=48) {Oval(O.X,O.Y,R,R,Col,N);}
    void Crown(V O,double S,double A)
    {
        const auto At=[&](double X,double Y){return O+V(X,Y)*S;};
        const C G=Tint(0xC47A17,A),L=Tint(0xFFDD72,A);
        Quad(At(-15,8),At(-19,-10),At(0,3),At(0,8),G);
        Quad(At(15,8),At(19,-10),At(0,3),At(0,8),G);
        Tri(At(-13,7),At(0,-15),At(13,7),L);
        Stroke(At(-15,12),At(15,12),4*S,G);
        for(double X:{-19.,0.,19.}) Disc(At(X,X==0?-15:-10),2.8*S,L,10);
        Disc(O,3.7*S,Tint(Wine,A),4);
        Stroke(At(-14,8),At(14,8),S,Tint(Pearl,A));
    }
    void Slot(V O,double T)
    {
        const double A=Ramp(T,0,.09)*Ramp(T,FMatch::LuckSeconds,.93);
        const C G=Tint(Gold,A),L=Tint(Pearl,A),Dark=Tint(Ink,A);
        Halo(O,167,149,Tint(0xFFE098,.58*A));
        Stroke(O+V(97,16),O+V(113,-35+32*Ramp(T,.25,0)),6,G);
        Disc(O+V(113,-35+32*Ramp(T,.25,0)),9,Tint(0xDF2539,A));
        Box(O,101,65,Dark); Box(O,98,62,G); Box(O,95,59,Tint(0x540D20,A));
        Box(O,89,38,Dark);
        for(double D:{-1.,1.}) for(int I=-6;I<=6;++I)
        {
            const V Q=O+V(I*13,D*49);
            Disc(Q,2.7,(I+int(T*18))%3?G:L,10);
            if(T>.73 && I%3==0) Star(Q,8,L);
        }
        for(int I=0;I<3;++I)
        {
            const V Q=O+V((I-1)*57,0);
            Box(Q,26,32,G);Box(Q,24,30,Tint(0xFFF1C7,A));
            const double Spin=FMath::Max(0.,.41+.155*I-T)*6.8;
            const int K=FMath::RoundToInt(Spin);
            const double D=Spin-K;
            const double Scale=1-.86*FMath::Abs(D);
            const V Center=Q+V(0,D*36);
            if(K%3==0) Crown(Center,Scale,A);
            else if(K%3==1) Disc(Center,15*Scale,Tint(Wine,A),4);
            else Star(Center,18*Scale,Dark);
            if(T>.72) Star(Q+V(14,-17),10,L);
        }
    }
    void Chips(V O,double T)
    {
        for(int I=-1;I<=1;++I)
        {
            const double H=T-.11-.037*(I+1);
            if(H<0 || H>.87) continue;
            const double Fall=FMath::Square(FMath::Min(1.,H/.342));
            const double X=O.X+I*63,Y=O.Y-123+236*Fall;
            const uint32 ColorId=I==0?0xB82540:I<0?0x136459:0x342447;
            const int N=I==0?10:7;
            const double Size=.55+.45*Ramp(H,0,.19);
            const double W=30*Size;
            if(H>.3) Halo({X,420},72,15,Tint(Gold,Ramp(H,.65,.33)));
            for(int J=0;J<N;++J)
            {
                const double A=Ramp(H,0,.085)*Ramp(H,.46+.037*J,.285+.037*J);
                if(A<=0) continue;
                const double B=Y-J*8*Size;
                Oval(X,B+5,W,10*Size,Tint(Ink,A));
                Oval(X,B,W,10*Size,Tint(ColorId,A));
                for(int K=-2;K<=2;++K)
                {
                    const double Angle=Tau*.25+K*.53+.12*(J%2);
                    const V Point=V(X,B)+Rad(Angle,W*.93,9*Size);
                    Stroke(Point,Point+V(0,5),4*Size,Tint(Pearl,A));
                }
                if(J==N-1)
                {
                    Ring({X,B},W,10*Size,1.3,Tint(Pearl,A));
                    Ring({X,B},W*.72,7*Size,1,Tint(Gold,A));
                    Star({X,B},7,Tint(Pearl,A));
                }
            }
            for(int J=0;J<9;++J)
            {
                const double Age=H-.28-J*.014;
                if(Age>0) Star(V(X,Y)+V(FMath::Sin(J*7.)*(18+Age*92),-Age*(50+20*J)),4,Tint(Pearl,Ramp(Age,.42,0)));
            }
        }
    }
    void Bomb(V O,double S,double A,double Time)
    {
        const V Neck=O+V(13,-36)*S;
        Box(Neck,12*S,10*S,Tint(Ink,A));
        const V Tip=O+V(46,-51)*S;
        Stroke(Neck,Neck+V(15,-16)*S,4*S,Tint(Gold,A));
        Stroke(Neck+V(15,-16)*S,Tip,4*S,Tint(Gold,A));
        Disc(O,39*S,Tint(Pearl,A));
        Disc(O,37*S,Tint(0x080911,A));
        Halo(O-V(14,17)*S,23*S,19*S,Tint(0x525469,A));
        Ring(O,29*S,29*S,4*S,Tint(0xC9D3E1,A),3.64,.94);
        Halo(Tip,24*S,24*S,Tint(0xFF952B,A));
        Star(Tip,S*(14+4*FMath::Sin(Time*40)),Tint(Pearl,A));
    }
    void Cards(V O,double S,double A,bool Royal)
    {
        static const TCHAR* const Court[]={TEXT("10"),TEXT("J"),TEXT("Q"),TEXT("K"),TEXT("A")};
        static const TCHAR* const Run[]={TEXT("1"),TEXT("2"),TEXT("3")};
        const int N=Royal?5:3;
        for(int I=0;I<N;++I)
        {
            const double D=I-(N-1)*.5;
            const V Q=O+V(D*(Royal?43:47),D*D*4)*S;
            const C Mark=Tint((Royal || I%2)?0xAA1832:Ink,A);
            Box(Q,25*S,39*S,Tint(Ink,A));
            Box(Q,23*S,37*S,Tint(0xFFF2D1,A));
            Box(Q,20*S,34*S,Tint(Gold,A));Box(Q,19*S,33*S,Tint(0xFFFAE7,A));
            Disc(Q+V(0,18)*S,8*S,Mark,4);
            Type(Q-V(0,9)*S,Royal?Court[I]:Run[I],30*S,Mark);
        }
    }
    void Surprise(V O,double T)
    {
        const double A=Ramp(T,.18,.32)*Ramp(T,1.13,.58);
        if(A<=0) return;
        const double Pop=Ramp(T,.29,.48);
        const V Q=O+V(0,52),Head=Q-V(0,94*Pop+10*FMath::Sin(T*28)*Pop);
        const C G=Tint(Gold,A),D=Tint(Ink,A),L=Tint(Pearl,A);
        for(int I=1;I<7;++I)
            Stroke(FMath::Lerp(Q,Head,(I-1)/6.)+V(I%2?12:-12,0),
                FMath::Lerp(Q,Head,I/6.)+V(I%2?-12:12,0),4,G);
        const V Lid=Q+V(-49,-30);
        Stroke(Lid,Lid+Rad(-Pop*1.98,98,98),10,G);
        Disc(Head,32,D); Disc(Head,29,L);
        for(double Sign:{-1.,1.})
        {
            const V Eye=Head+V(Sign*12,-3);
            Stroke(Eye+V(-5,-5),Eye+V(5,5),3,D);
            Stroke(Eye+V(-5,5),Eye+V(5,-5),3,D);
            Stroke(Head+V(Sign*5,-19),Head+V(Sign*28,-46),12,Tint(Wine,A));
            Disc(Head+V(Sign*28,-46),6,G);
        }
        Ring(Head+V(0,6),14,10,4,D,.18,2.8);
        Box(Q,50,31,G); Box(Q,46,27,Tint(Wine,A));Disc(Q,19,G,4);Star(Q,14,L);
        for(int I=0;I<7;++I)
        {
            const double Angle=3.05+I*.53;
            Stroke(Head+Rad(Angle,45,51),Head+Rad(Angle,64,66),4,Tint(Pearl,A*Pop));
        }
    }
    void Sword(V Q)
    {
        const C L=Tint(0xEAF9FF,1),G=Tint(Gold,1);
        Stroke(Q+V(-10,11),Q+V(-2,3),4,G);
        Stroke(Q+V(-10,3),Q+V(-2,11),2,G);
        Stroke(Q+V(-6,6),Q+V(-2,2),5,L);
        Tri(Q+V(1,-4),Q+V(6,0),Q+V(10,-12),L);
        Stroke(Q+V(-6,-2),Q+V(0,-6),2,Tint(0xFF5148,1));
    }
    void Joker(V O,double T)
    {
        const double A=Ramp(T,0,.12)*Ramp(T,1.02,.71);
        const double Tear=Ramp(T,.44,.99);
        if(T<0) return;
        Halo(O,140,160,Tint(Gold,.55*A));
        if(T<.44)
        {
            Box(O,61,89,Tint(Ink,A));Box(O,58,86,Tint(Gold,A));
            Box(O,55,83,Tint(0xFFF6DC,A));Box(O,48,76,Tint(Wine,A));
            Box(O,45,73,Tint(0x211729,A));
            Crown(O-V(0,27),1.65,A);
            Type(O+V(0,16),TEXT("JOKER"),26,Tint(Pearl,A));
            for(int I=-1;I<=1;++I) Star(O+V(I*18,47),I==0?12:6,Tint(Gold,A));
        }
        else if(A>0)
        {
            // Shared irregular edges meet at the start of the tear.
            const auto Corner=[](int X,int Y)
            {
                return V((X-2)*29+(X==0||X==4?0:9*FMath::Sin(X*17+Y*4.3)),
                    (Y-3)*28+(Y==0||Y==6?0:6*FMath::Cos(X+Y*3.5)));
            };
            for(int I=0;I<4;++I) for(int J=0;J<6;++J)
            {
                const double Dir=I<2?-1:1;
                const V Center((I-1.5)*29,(J-2.5)*28);
                const V Travel=V(Dir*(40+J*10),-62+J*11+98*Tear)*Tear;
                const double R=Tear*(J+1)*Dir;
                const auto Point=[&](int X,int Y)
                {
                    const V B=Corner(X,Y)-Center;
                    return O+Center+Travel+(B*FMath::Cos(R)+V(-B.Y,B.X)*FMath::Sin(R))*(1-.65*Tear);
                };
                const V B=Point(I,J),D=Point(I+1,J),E=Point(I+1,J+1),F=Point(I,J+1);
                Parchment(B,D,E,F,A,I,J);
                if(J==3) Type((B+E)*.5,I==0?TEXT("J"):I==1?TEXT("O"):I==2?TEXT("K"):TEXT("ER"),20*(1-Tear),Tint(Pearl,A));
            }
        }
        const double Glow=Ramp(T,.65,.97)*Ramp(T,1.34,1.);
        Halo(O,123,167,Tint(Pearl,.75*Glow));
        for(int I=0;I<14;++I) Star(O+Rad(I*Tau/14,103,125),9,Tint(Pearl,Glow));
        Type(O-V(0,78),TEXT("+7"),42,Tint(0x69FFD8,Glow));
    }
    void Parchment(V B,V D,V E,V F,double A,int I,int J)
    {
        Quad(B,D,E,F,Tint(0x211729,A));
        Stroke(B,D,1.5,Tint(Pearl,A));Stroke(B,F,1.5,Tint(Pearl,A));
        if(I==0) Stroke(B,F,6,Tint(Gold,A));
        if(I==3) Stroke(D,E,6,Tint(Gold,A));
        if(J==0) Stroke(B,D,6,Tint(Gold,A));
        if(J==5) Stroke(E,F,6,Tint(Gold,A));
        if(J==2 || J==1) Star((B+E)*.5,12,Tint(Gold,A));
    }
    void Wheel(ECard Reward,double T)
    {
        const V O(600,326);
        const double A=1.;
        const C G=Tint(Gold,A),L=Tint(Pearl,A),D=Tint(Ink,A);
        Band(-View.Ox/View.Scale,-View.Oy/View.Scale,View.Canvas->SizeX/View.Scale,
            View.Canvas->SizeY/View.Scale,Tint(0x0B0711,A*.92));
        Halo(O,525,380,Tint(0x95562C,.57*A));
        for(double Sign:{-1.,1.})
        {
            const V Center=O+V(Sign*368,0);
            for(int J=-3;J<=3;++J)
            {
                const V Root=O+V(Sign*234,J*10);
                const V Tip=Root+V(Sign*(231-FMath::Abs(J)*47),0);
                Stroke(Root,Tip,1,Tint(Gold,.46*A));
                Disc(Tip,2.5,G,4);
            }
            Disc(Center,38,D,4);Disc(Center,34,G,4);Disc(Center,32,D,4);
            Star(Center,22,L);
            for(int J=0;J<15;++J)
            {
                const double Angle=J*.93;
                Star(Center+Rad(Angle,115,166),2+2*FMath::Sin(T*5+J),Tint(Pearl,.55*A));
            }
        }
        const double Start=-Tau*.225;
        const int Pick=Reward==ECard::Straight?0:Reward==ECard::Bomb?1:2;
        const double Edges[]={0,.50,.95,1.};
        const double End=(Edges[Pick]+Edges[Pick+1])*.5;
        const double Turns=4+End;
        const double Progress=FMath::Min(1.,T/2.24);
        const double Pointer=Start+Tau*Turns*(1-FMath::Pow(1-Progress,3.));
        Disc(O,221,D,120);Ring(O,218,218,3,G);Ring(O,202,202,3,L);
        for(int I=0;I<80;++I)
        {
            const double Angle=I*Tau/80;
            const V Q=O+Rad(Angle,210,210);
            if(I%5==0) Star(Q,6,L);
            else Disc(Q,2.1,G,8);
        }
        const uint32 Colors[]={0x095145,0x731C34,0xB58137};
        const TCHAR* Names[]={TEXT("顺子"),TEXT("炸弹"),TEXT("Joker")};
        const TCHAR* Odds[]={TEXT("50%"),TEXT("45%"),TEXT("5%")};
        for(int I=0;I<3;++I)
        {
            const double Angle=Start+Tau*Edges[I],Span=Tau*(Edges[I+1]-Edges[I]);
            const bool Won=T>=2.2 && Pick==I;
            const C Light=Tint(Colors[I],A);
            const C Shade=FMath::Lerp(Light,D,.54f);
            for(int K=0;K<80;++K)
                ShadeSector(O,Angle+Span*K/80,Angle+Span*(K+1)/80,Shade,Light);
            Ring(O,194,194,Won?5:1,Won?L:G,Angle,Span);
            Stroke(O,O+Rad(Angle,201,201),2.8,G);
            for(int J=1;J<12 && I!=2;++J)
            {
                const V Pin=O+Rad(Angle+Span*J/12.,181,181);
                Disc(Pin,J%3?2:4,Tint(Pearl,A*.6),4);
            }
            const V TextPos=O+Rad(Angle+Span*.5,I==2?153:122,I==2?153:122);
            Type(TextPos-V(0,11),Names[I],I==2?16:32,I==2?D:L);
            Type(TextPos+V(0,14),Odds[I],I==2?15:21,I==2?D:L);
        }
        const V Axis=Rad(Pointer,1,1),N(-Axis.Y,Axis.X);
        const V Tail=O+Axis*238;
        Tri(Tail-N*18,Tail+N*18,O+Axis*181,D);
        Tri(Tail-N*15,Tail+N*15,O+Axis*185,G);
        Tri(Tail,Tail+N*13,O+Axis*188,L);
        Disc(Tail,9,D);Disc(Tail,6,L,4);
        Disc(O,43,G);Disc(O,39,D);Ring(O,34,34,1,G);Crown(O,1.23,A);
        Type({600,58},TEXT("狂 赌 深 渊"),34,L);
        const auto Title=T<2.24?FString(TEXT("KING    /    HIGH STAKES")):
            FString::Printf(TEXT("赢得   ·   %s"),Names[Pick]);
        Type({600,599},*Title,T<2.24?20:31,L);
        if(T>=2.24) Star(O+Axis*199,13,L);
    }
    void ShadeSector(V O,double B,double D,C Dark,C Light)
    {
        Shade(O,O+Rad(B,200,200),O+Rad(D,200,200),Dark,Light,Light);
    }
    void GoldRim(double T)
    {
        const double W=View.Canvas->SizeX,H=View.Canvas->SizeY,S=View.Scale;
        const double A=Ramp(T,0,.36);
        const V Shift(-View.Ox/S,-View.Oy/S);
        const double X=W/S,Y=H/S;
        const C Clear(0,0,0,0);
        for(int I=0;I<4;++I)
        {
            const V B=Shift+V(I==1||I==2?X:0,I>=2?Y:0);
            const V D=V(I==0?X:I==2?-X:0,I==1?Y:I==3?-Y:0);
            const V N=V(-D.Y,D.X).GetSafeNormal();
            const C Dark=Tint(0x2A1308,.82*A);
            Fade(B,B+D,B+D+N*37,B+N*37,Dark,Dark,Clear,Clear);
            Stroke(B+N*4,B+D+N*4,1,Tint(Gold,.7*A));
            for(int J=0;J<3;++J)
            {
                V Last=B;
                for(int K=0;K<=84;++K)
                {
                    const double U=K/84.,Phase=U*12+T*.73+J*2.1+I;
                    const V Q=B+D*U+N*(10+J*3+(10+J*2)*FMath::Sin(Phase));
                    if(K>0) Stroke(Last,Q,.6+2.7*FMath::Square(FMath::Cos(Phase)),Tint(J==1?Pearl:Gold,A*.64));
                    Last=Q;
                }
            }
            for(int J=0;J<54;++J)
            {
                const double Z=I*91+J*1.618;
                const double U=FMath::Frac(Z+T*(I%2?.08:.024)*(I==3?-1:1)+100);
                const double Depth=6+FMath::Square(FMath::Sin(Z*47+T*.54))*(I==2?13:J%6?23:48);
                const V Q=B+D*U+N*Depth;
                const double Blink=FMath::Square(FMath::Sin(Z*8+T*2));
                const V R=Rad(Z+T,5,5),F=V(-R.Y,R.X)*(.1+.5*Blink);
                Quad(Q-R-F,Q+R-F,Q+R+F,Q-R+F,Tint(J%3?Gold:Pearl,A*(.26+.68*Blink)));
                if(J%8==0)
                {
                    Halo(Q,28,28,Tint(Gold,.34*A*Blink));
                    Star(Q,12*Blink,Tint(Pearl,A));
                }
            }
        }
    }
};
}

void FStageView::DrawCasino(const FMatch& Game) const
{
    Casino::FTable P(*this);
    if(Game.LocalUltimate()!=ECard::Abyss) return;
    if(Game.WheelRemaining>0) P.Wheel(Game.Player().Prize(),FMatch::WheelSeconds-Game.WheelRemaining);
    else P.GoldRim(Game.GoldTime);
    if(!P.Tris.IsEmpty()) P.Flush();
}

void FStageView::DrawKing(const FMatch& Game) const
{
    using namespace Casino;
    FTable P(*this);
    const bool Playing=Game.Stage==EStage::Playback;
    const double T=Game.Elapsed;
    for(bool Left:{true,false})
    {
        const FCharacter& Side=Left?Game.Player():Game.Bot();
        const FCharacter& Other=Left?Game.Bot():Game.Player();
        const FAction Act=Game.Current(Left),Incoming=Game.Current(!Left);
        const double X=Left?265:935;
        const V O(X,293);
        if(Playing && T<0 && Act.Jackpot()) P.Slot(O-V(14,0),T+FMatch::LuckSeconds);
        if(Playing && T>=0 && T<FMatch::BeatSeconds)
        {
            if(Other.Hero==EHero::King && Incoming.Strikes())
            {
                P.Chips(O,T);
                if(Incoming.Id==ECard::Bluff) P.Surprise(O,T);
            }
            if(!Act.Cancelled)
            {
                const double Alpha=Ramp(T,0,.16)*Ramp(T,1.03,.54);
                if(Act.Id==ECard::Royal) P.Cards(O,.68+.32*Ramp(T,0,.24),Alpha,true);
                if(Act.Id==ECard::AllIn)
                {
                    P.Halo(O,119,60,Tint(0x330615,Alpha));
                    const V Pos=O-V(0,T*35);
                    P.Type(Pos+V(2,3),TEXT("ALL IN!!!"),48,Tint(Ink,Alpha));
                    P.Type(Pos,TEXT("ALL IN!!!"),48,Tint(0xFF2433,Alpha));
                }
            }
        }
        if(Playing && Side.Reviving && T>=FMatch::BeatSeconds)
            P.Joker(O,T-FMatch::BeatSeconds);
        const auto Slot=[&](int I){return V(X-82+I*36,149);};
        const bool Dealing=Playing && !Act.Cancelled && (Act.Id==ECard::Straight || Act.Id==ECard::Bomb) && T>=0;
        const bool Reward=!Playing && Left && (Side.Prize()==ECard::Straight || Side.Prize()==ECard::Bomb);
        const double Age=Dealing?T:Game.GoldTime;
        const ECard Moving=Dealing?Act.Id:Side.Prize();
        const int Target=Dealing && !Game.bApplied?Side.Badges.Num()-(Side.Badges.Contains(ECard::Bomb)?1:0):Side.Badges.FindLast(Moving);
        const bool Flying=(Dealing || Reward) && Age<1.05;
        for(int I=0;I<Side.Badges.Num();++I)
        {
            if(Flying && I==Target && (!Dealing || Game.bApplied)) continue;
            const V Q=Slot(I);
            P.Box(Q,16,15,Tint(Gold,1));P.Box(Q,14.5,13.5,Tint(Ink,1));
            switch(Side.Badges[I])
            {
                case ECard::Bomb: P.Bomb(Q+V(-1,2),.25,1,T);break;
                case ECard::Straight:
                    for(int J=-1;J<=1;++J) P.Box(Q+V(8*J,0),3.65,7,Tint(0xFFE9AC,1));
                    P.Type(Q,TEXT("123"),12,Tint(Wine,1));break;
                case ECard::Roulette:P.Sword(Q);break;
                default:break;
            }
        }
        if(Flying && Target>=0)
        {
            const double U=Ramp(Age,.54,1.05),A=Ramp(Age,0,.15);
            const V Q=FMath::Lerp(O,Slot(Target),U)+V(0,-22*FMath::Sin(U*UE_DOUBLE_PI));
            P.Halo(Q,100-75*U,76-53*U,Tint(Gold,A*.58));
            if(Moving==ECard::Bomb) P.Bomb(Q,1-.74*U,A,Age);
            else P.Cards(Q,1-.79*U,A,false);
        }
    }
    if(!P.Tris.IsEmpty()) P.Flush();
}
}
