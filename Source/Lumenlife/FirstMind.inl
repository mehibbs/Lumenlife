// The First Tide, between the descent and the introduction of the founder.
// Animate a sparse view of the actual recurrent controller. Each filament
// samples a synapse. The 32 inputs include the constant bias.
if(T>11.5f && T<20.8f && Hero){
    LLMind Mind;
    FVector2D Centre;
    if(Sim.Mind(Hero->Id,Mind) && PC->ProjectWorldLocationToScreen(
        Hero->Position+FVector::UpVector*(.42f*Hero->Radius),Centre)){
        const float Sea=Reveal(11.5f,12.6f,20.f,20.8f);
        const float Learn=FMath::SmoothStep(15.8f,16.6f,T);
        const float Phase=FMath::Clamp(float(Sim.Cursor()-Mind.tick)/6.f,0.f,1.f);
        const float Error=FMath::Abs(Mind.error);
        const float Surprise=Error/(Error+.019f);
        const float Update=Mind.change/(Mind.change+.004f);
        const FLinearColor Ember(1.f,.44f,.21f);
        const FLinearColor ReturnLight=Mind.error<0.f?Ember:Gold;
        const FLinearColor Lilac(.55f,.55f,1.f);
        const float CX=.5f*W;
        const float CY=FMath::Clamp(float(Centre.Y),.34f*H,.46f*H);
        // Unfold from the swimmer and gather back into it at the handoff.
        // Hold the graph still between these motions so the pulses read.
        const float Open=Reveal(11.48f,12.88f,19.8f,20.82f);
        // Leave the middle clear even when a wide lens enlarges the animal.
        const float Spread=FMath::Lerp(1.f,1.23f,FMath::SmoothStep(1.78f,2.39f,W/H));
        const auto Point=[&](float X,float Y){
            return FMath::Lerp(Centre,FVector2D(CX+X*K*Spread,CY+Y*K),double(Open));
        };

        FCanvasTriangleItem Ink(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
        Ink.BlendMode=SE_BLEND_Translucent;
        auto& Batch=Ink.TriangleList;
        Batch.Reset(9600);
        const auto Tri=[&](FVector2D P,FVector2D Q,FVector2D R,FLinearColor C,FLinearColor D,FLinearColor E){
            FCanvasUVTri& V=Batch.AddDefaulted_GetRef();
            V.V0_Pos=P;V.V1_Pos=Q;V.V2_Pos=R;
            V.V0_UV=V.V1_UV=V.V2_UV=FVector2D::ZeroVector;
            V.V0_Color=C;V.V1_Color=D;V.V2_Color=E;
        };
        const auto Glow=[&](FVector2D P,float Radius,FLinearColor C){
            if(C.A<.004f)return;
            const FLinearColor Clear=Alpha(C,0.f);
            const int32 Sides=Radius>5.f?18:10;
            FVector2D Last=P+FVector2D(Radius*K,0.);
            for(int32 J=1;J<=Sides;J++){
                float Sn,Cs;FMath::SinCos(&Sn,&Cs,(2.f*PI/Sides)*J);
                const FVector2D Next=P+FVector2D(Cs,Sn)*(Radius*K);
                Tri(P,Last,Next,C,Clear,Clear);
                Last=Next;
            }
        };
        // One graduated veil behind both captions. No hard edge at the handoff.
        const FLinearColor Deep=Alpha(Navy,.89f*Sea),Air=Alpha(Navy,0.f);
        const FVector2D TL(0.,.56f*H),TR(W,.56f*H),BL(0.,H),BR(W,H);
        Tri(TL,TR,BL,Air,Air,Deep);Tri(BL,TR,BR,Deep,Air,Deep);
        // In a wild sea a second swimmer can pass directly under the fan.
        // Attenuate only the wings, leaving the central portrait untouched.
        for(int32 Side:{-1,1}){
            const float Outer=Side<0?0.f:W,Inner=CX+Side*163.f*K*Spread;
            const FLinearColor Shade=Alpha(Navy,.65f*Sea);
            Tri({Outer,0},{Outer,H},{Inner,H},Shade,Shade,Air);
            Tri({Outer,0},{Inner,H},{Inner,0},Shade,Air,Air);
        }

        // A six-tick decision sends light through the fan. In the second
        // beat a warm pulse travels back, scaled by the prediction error.
        const auto Thread=[&](FVector2D From,FVector2D To,float Arc,float Strength,float Pulse,FLinearColor Hue){
            const auto Curve=[&](float U){
                const float Ease=U*U*(3.f-2.f*U);
                return FVector2D(FMath::Lerp(From.X,To.X,double(U)),
                    FMath::Lerp(From.Y,To.Y,double(Ease))+4.f*K*Arc*U*(1.f-U));
            };
            const FLinearColor Base=Alpha(Hue,Sea*(.145f+.60f*Strength));
            const FLinearColor Clear=Alpha(Hue,0.f);
            const float Half=FMath::Max(1.f,(.93f+Strength)*K);
            const FVector2D Edge(0.,Half);
            FVector2D Last=From;
            for(int32 J=1;J<=14;J++){
                const FVector2D Next=Curve(J/14.f);
                for(int32 Sign:{-1,1}){
                    const FVector2D Rim=Edge*double(Sign);
                    Tri(Last,Next,Last+Rim,Base,Base,Clear);
                    Tri(Last+Rim,Next,Next+Rim,Clear,Base,Clear);
                }
                Last=Next;
            }
            const float Light=Sea*Strength*FMath::Lerp(1.f,.45f+.55f*Surprise,Learn)*
                FMath::SmoothStep(0.f,.12f,Pulse)*(1.f-FMath::SmoothStep(.88f,1.f,Pulse));
            if(Light>.012f){
                const FVector2D P=Curve(Pulse);
                Glow(P,12.f,Alpha(Hue,.55f*Light));
                Glow(P,3.7f,Alpha(White,Light));
            }
        };
        const auto Tone=[&](float Value){
            return FMath::Lerp(Value<0.f?Lilac:Mint,ReturnLight,Learn*(.40f+.58f*Surprise));
        };
        const auto Pearl=[&](FVector2D P,float Radius,float V,float Flash){
            const float Level=FMath::Min(1.f,FMath::Abs(V));
            const float R=Radius*(.78f+.62f*Level+.22f*Flash);
            const FLinearColor Hue=Tone(V);
            Glow(P,R*4.3f,Alpha(Hue,Sea*(.13f+.26f*Level+.22f*Flash)));
            Glow(P,R*1.6f,Alpha(Hue,Sea*(.49f+.46f*Level)));
            Glow(P,R*.75f,Alpha(White,Sea*(.60f+.40f*Flash)));
        };

        // Five memory cells on either side of the mantle. The smaller
        // inner lights record their activations on the preceding decision.
        FVector2D Cells[10];
        for(int32 J=0;J<10;J++){
            const int32 Side=J<5?-1:1;
            const float Y=float(J%5-2);
            Cells[J]=Point(Side*(289.f-14.f*Y*Y),Y*73.f);
        }
        const float Inward=FMath::Clamp(2.1f*Phase,0.f,1.f);
        const float Outward=FMath::Clamp(2.1f*Phase-1.1f,0.f,1.f);
        for(int32 I=0;I<32;I++){
            const float Y=(I-15.5f)/15.5f;
            const FVector2D Tip=Point(-545.f+64.f*Y*Y,Y*177.f);
            const float Value=Mind.inputs[I];
            const int32 Close=FMath::RoundToInt(2.f+2.f*Y);
            for(int32 J=0;J<5;J++){
                if(J!=Close && (FMath::Abs(J-Close)!=1 || FMath::Abs(Value)<.06f))continue;
                const float Weight=FMath::Abs(Mind.hidden[J][I]);
                const float Power=FMath::Min(1.f,8.f*Weight*FMath::Abs(Value));
                Thread(Tip,Cells[J],-24.f*Y,Power,FMath::Lerp(Inward,1.f-Outward,Learn),Tone(Value));
            }
            Pearl(Tip,3.5f,Value,0.f);
        }
        FVector2D Motor[4];
        for(int32 I=0;I<4;I++){
            const float Y=(I-1.5f)/1.5f;
            Motor[I]=Point(513.f-40.f*Y*Y,137.f*Y);
            for(int32 J=5;J<10;J++){
                const float Power=FMath::Min(1.f,14.f*FMath::Abs(Hero->Memory[J]*Mind.motorWeights[I][J]));
                Thread(Cells[J],Motor[I],19.f*Y,Power,FMath::Lerp(Outward,1.f-Inward,Learn),Tone(Hero->Motor[I]));
            }
            Pearl(Motor[I],9.f,Hero->Motor[I],Learn*Surprise);
        }
        for(int32 J=0;J<10;J++){
            const int32 Side=J<5?-1:1;
            const float Y=float(J%5-2);
            const float Weight=FMath::Abs(Mind.hidden[J][32+J]*Mind.previous[J]);
            const float Power=FMath::Min(1.f,10.f*Weight);
            const FVector2D Echo=Point(Side*(218.f-11.f*Y*Y),46.f*Y);
            Thread(Echo,Cells[J],16.f*Y,Power,Inward,Tone(Mind.previous[J]));
            Pearl(Echo,4.f,Mind.previous[J],0.f);
            Pearl(Cells[J],10.f,Hero->Memory[J],Learn*Update);
        }
        Canvas->DrawItem(Ink);

        const TCHAR* Controls[]={TEXT("Turn"),TEXT("Thrust"),TEXT("Exchange"),TEXT("Signal")};
        for(int32 I=0;I<4;I++)
            Label(Controls[I],float(Motor[I].X)+20*K,float(Motor[I].Y)-10*K,19,
                Alpha(White,.96f*Sea*FMath::SmoothStep(.64f,.98f,Open)));
        if(!A->bFreeze){
            const float Sense=Reveal(11.65f,12.42f,15.56f,16.08f);
            const float Reinforce=Reveal(16.08f,16.61f,20.f,20.75f);
            if(Sense>.001f){
                Label(TEXT("Every Lume has its own neural network"),CX,.755f*H,42,Alpha(White,Sense),.5f);
                Label(Sim.HasSocialMemory()?TEXT("10 memory cells and four social cues shape each move."):
                    TEXT("32 inputs and 10 memory cells shape each move."),CX,.829f*H,24,Alpha(Mint,Sense),.5f);
            }
            if(Reinforce>.001f){
                Label(TEXT("Reinforcement learning"),CX,.755f*H,42,Alpha(White,Reinforce),.5f);
                Label(TEXT("The network adjusts when rewards differ from its predictions."),CX,.829f*H,24,Alpha(Gold,Reinforce),.5f);
            }
        }
    }
}
