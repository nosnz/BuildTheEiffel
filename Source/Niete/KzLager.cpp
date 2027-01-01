// Fuellt die Welt: Material und Wagen auf der Baustelle, Gaerten im Vorort, Tauben, Leute mit Aufgaben. Alles in Metern
#include "KzWelt.h"
#include "KzParis.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "KzSprache.h"
#include "Engine/StaticMesh.h"
static float Zf(int32 I) { return FMath::Frac(FMath::Sin(I * 78.233f) * 43758.547f); }
TArray<AKzWelt::FHind> AKzWelt::Hinder;
void AKzWelt::LagerBau()
{
	struct FO { const TCHAR* N; float X, Y, D; }; Hinder.Reset(); LagerZ.Reset();
	static const FO Bau[] = {
		// Suedstreifen neben dem Baufeld
		{ TEXT("LMast"), 73, 47.5f, -90 }, { TEXT("LWagen"), 80, 52, 180 }, { TEXT("LPause"), 80.5f, 47.4f, 8 }, { TEXT("LWagen"), 88.5f, 53, 176 }, { TEXT("LPlan"), 95, 49.5f, -90 }, { TEXT("LKarre"), 98.5f, 47.6f, 30 }, { TEXT("LTraeger"), 104, 51.5f, 0 }, { TEXT("LMast"), 108.5f, 47.5f, -90 }, { TEXT("LBleche"), 111, 51, 4 }, { TEXT("LKisten"), 117, 51.5f, 15 }, { TEXT("LZiegel"), 98, 52.5f, 10 }, { TEXT("LSand"), 117, 56.5f, 0 }, { TEXT("LTraeger"), 104, 56, 3 }, { TEXT("LTrommel"), 111, 55.5f, 40 },
		// Nordstreifen, der Aufzug bei x 70 bleibt frei
		{ TEXT("LMast"), 82, -47.5f, 90 }, { TEXT("LRohre"), 85, -51.5f, 0 }, { TEXT("LSaecke"), 90.5f, -50, 5 }, { TEXT("LTrommel"), 94, -50.5f, 0 }, { TEXT("LTrommel"), 96.5f, -51.5f, 70 }, { TEXT("LGeruest"), 102, -52, 180 }, { TEXT("LFass"), 108, -50, 0 }, { TEXT("LMast"), 112, -47.5f, 90 }, { TEXT("LWagen"), 116, -53.5f, 2 }, { TEXT("LKarre"), 105, -47.8f, 160 }, { TEXT("LTraeger"), 88, -56.5f, 0 }, { TEXT("LSaecke"), 90.6f, -47.8f, 88 }, { TEXT("LKisten"), 96, -56, 0 },
		// zwischen den Turmfuessen
		{ TEXT("LTraeger"), -12, 20, 0 }, { TEXT("LTraeger"), -12, 23, 2 }, { TEXT("LBleche"), -3, 21, 90 }, { TEXT("LRohre"), 6, 22, 0 }, { TEXT("LGeruest"), 17, 25, 0 }, { TEXT("LFass"), 13, 19, 20 }, { TEXT("LMast"), -24, 16, 0 }, { TEXT("LMast"), 24, -16, 180 }, { TEXT("LSaecke"), -20, 19, 0 }, { TEXT("LKisten"), 22, 20, 40 },
		{ TEXT("LSand"), -14, -22, 0 }, { TEXT("LZiegel"), -9.5f, -20, 5 }, { TEXT("LZiegel"), -7.8f, -20.2f, -4 }, { TEXT("LKarre"), -11, -18, 200 }, { TEXT("LTrommel"), -2, -21, 20 }, { TEXT("LTraeger"), 7, -22, 0 }, { TEXT("LBleche"), 15, -21, 0 }, { TEXT("LFass"), 20, -22, 60 }, { TEXT("LRohre"), 6.5f, -26, 0 }, { TEXT("LGeruest"), -21, -26, 180 },
		{ TEXT("LWagen"), -47, 15, 180 }, { TEXT("LPause"), -47, 10.5f, 0 }, { TEXT("LWagen"), -47, -15, 0 }, { TEXT("LKisten"), -40, -13, 25 }, { TEXT("LMast"), -38, 9, 0 }, { TEXT("LPlan"), -38, -9, 0 }, { TEXT("LTraeger"), -47, -21, 0 }, { TEXT("LFass"), -40, 15, 0 },
		// Storage bays: measured rows on the forge side (raw materials) and workbench side (finished steel).
		{ TEXT("LTraeger"), 88, 27, 0 }, { TEXT("LTraeger"), 88, 31, 0 }, { TEXT("LBleche"), 96, 27, 90 }, { TEXT("LRohre"), 96, 31, 90 }, { TEXT("LKisten"), 103, 27, 0 }, { TEXT("LKisten"), 103, 31, 0 }, { TEXT("LFass"), 105.5f, 27, 0 }, { TEXT("LTrommel"), 105.5f, 31, 0 }, { TEXT("LKarre"), 100.5f, 35, 90 }, { TEXT("LGeruest"), 79, 35, 0 },
		{ TEXT("LSand"), 88, -27, 0 }, { TEXT("LSand"), 88, -33, 0 }, { TEXT("LSaecke"), 96, -27, 0 }, { TEXT("LSaecke"), 96, -31, 0 }, { TEXT("LZiegel"), 103, -27, 0 }, { TEXT("LZiegel"), 103, -30, 0 }, { TEXT("LFass"), 105.5f, -27, 0 }, { TEXT("LTrommel"), 105.5f, -31, 0 }, { TEXT("LKarre"), 100.5f, -35, 270 }, { TEXT("LKisten"), 79, -35, 0 } };
	static const FO Vor[] = {
		{ TEXT("LBeet"), 1.5f, 15.5f, 0 }, { TEXT("LBeet"), 1.5f, 18.3f, 0 }, { TEXT("LSchaukel"), -14, 22, 0 }, { TEXT("LGartentisch"), -5, 22.5f, 30 }, { TEXT("LVogel"), 6, 14.5f, 0 }, { TEXT("LHund"), 3.5f, -15.5f, 0 }, { TEXT("LBeet"), -13, -23, 90 }, { TEXT("LGartentisch"), 0, -26, 0 }, { TEXT("LVogel"), -2, -14, 40 }, { TEXT("LBeet"), 3, -35, 0 }, { TEXT("LSchaukel"), 0, 38, 20 }, { TEXT("LGartentisch"), -7, 53, 0 }, { TEXT("LBeet"), 2, 46, 0 }, { TEXT("LHund"), 3, -52, 0 },
		{ TEXT("LTonne"), 9.35f, 16, 0 }, { TEXT("LTonne"), 9.35f, -13.5f, 0 }, { TEXT("LTonne"), 9.35f, 46, 0 }, { TEXT("LTonne"), 9.35f, -44, 0 }, { TEXT("LTonne"), 26.3f, -9, 180 }, { TEXT("LTonne"), 26.3f, 29, 180 }, { TEXT("LTonne"), 26.3f, -51, 180 }, { TEXT("LRad"), 9.1f, 9, 90 }, { TEXT("LRad"), 9.1f, -20, 90 }, { TEXT("LRad"), 26.5f, 12, 90 },
		{ TEXT("LBeet"), 31, 9, 90 }, { TEXT("LBeet"), 31, -7, 90 }, { TEXT("LGartentisch"), 31, 26, 0 }, { TEXT("LHund"), 30.5f, 20.5f, 180 }, { TEXT("LSchaukel"), 31, -21, 0 }, { TEXT("LGartentisch"), 31.5f, -36, 0 }, { TEXT("LBeet"), 31, 48, 90 }, { TEXT("LVogel"), 29, 2, 180 }, { TEXT("LBeet"), 31, -47, 90 },
		{ TEXT("LStrom"), 26, -108, 0 }, { TEXT("LStrom"), 26, -84, 0 }, { TEXT("LStrom"), 26, -60, 0 }, { TEXT("LStrom"), 26, -36, 0 }, { TEXT("LStrom"), 26, -12, 0 }, { TEXT("LStrom"), 26, 12, 0 }, { TEXT("LStrom"), 26, 36, 0 }, { TEXT("LStrom"), 26, 60, 0 }, { TEXT("LStrom"), 26, 84, 0 } };
	TArray<FVector> Fest; for (const FKzParis::FDing& D : FKzParis::Get().Dinge) if (D.Ort.X > -90 && D.Ort.X < 150 && FMath::Abs(D.Ort.Y) < 90) { const FString& N = FKzParis::Netze()[D.Netz]; if (N.StartsWith(TEXT("SM_P_Baum")) || N == TEXT("SM_P_Laterne") || N == TEXT("SM_P_Bank")) Fest.Add(D.Ort); }
	auto Reihe = [&](const FO* L, int32 Zahl, bool bM)
	{
		TMap<FString, int32> Nr; for (int32 I = 0; I < Zahl; ++I)
		{
			const FO& O = L[I]; const FString N = FString(TEXT("SM_G_")) + O.N; UStaticMesh* Ne = Netz(N); if (!Ne) { UE_LOG(LogTemp, Error, TEXT("KZFEHLER Modell fehlt %s"), *N); continue; } const FBox B = Ne->GetBoundingBox(); FHind H; H.O = FVector2D(O.X, O.Y); H.G = O.D; H.Mi = FVector2D(B.GetCenter()) / 100; H.H = FVector2D(B.GetExtent()) / 100;
			if (FCString::Strcmp(O.N, TEXT("LStrom")) == 0) { H.Mi = FVector2D::ZeroVector; H.H = FVector2D(.12, .12); } if (FCString::Strcmp(O.N, TEXT("LMast")) == 0) { H.Mi = FVector2D::ZeroVector; H.H = FVector2D(.45, .45); }
			if (!bM) { const FVector2D Mi = H.O + FVector2D(FRotator(0, H.G, 0).RotateVector(FVector(H.Mi, 0))); bool bWeg = false; for (const FVector& F : Fest) if (FVector2D::Distance(FVector2D(F), Mi) < H.H.Size() + 1) bWeg = true; if (bWeg) { UE_LOG(LogTemp, Display, TEXT("KZLAGER %s bei %.0f %.0f steht einem Baum im Weg"), O.N, O.X, O.Y); continue; } } else H.O += FVector2D(MineO());
			int32& K = Nr.FindOrAdd(N, -1); if (K < 0) { auto* C = Schar(N); if (bM) C->AttachToComponent(MineW, FAttachmentTransformRules::KeepRelativeTransform); C->SetRelativeScale3D(FVector(bM ? 1 : 1 / W)); K = LagerK.Add(C); }
			const FTransform T(FRotator(0, O.D, 0), FVector(O.X, O.Y, bM ? (O.X > 23 && O.X < 27 ? .02f : .0f) : .02f) * 100); H.K = K; H.I = LagerK[K]->AddInstance(T); Setz(LagerK[K], H.I, FLinearColor(.9f + .2f * Zf(I), .9f + .2f * Zf(I), .9f + .2f * Zf(I)));
			if (!bM) for (int32 C = 0; C < Kz::BX * Kz::BY; ++C) { const FVector2D V = FVector2D(FRotator(0, H.G, 0).UnrotateVector(FVector(Kz::ZellOrt(C) - H.O, 0))) - H.Mi; if (FMath::Abs(V.X) < H.H.X + 1 && FMath::Abs(V.Y) < H.H.Y + 1) H.Zellen.Add(C); } H.bMine = bM; Hinder.Add(H);
		}
	};
	Reihe(Bau, UE_ARRAY_COUNT(Bau), false); Reihe(Vor, UE_ARRAY_COUNT(Vor), true);	// Authored yard furniture: organised work surfaces rather than disconnected props.
	// These low, purely visual planks do not alter collision or interactible stations.
	{
		auto* Plattform = Schar(TEXT("SM_Block"), false); Plattform->SetRelativeScale3D(FVector(1 / W)); Plattform->SetCullDistances(7500, 10000);
		auto Brett = [&](const FVector& P, const FVector& Abm, const FLinearColor& Farbton) {
			const int32 Index = Plattform->AddInstance(FTransform(FRotator::ZeroRotator, P * 100, Abm)); Setz(Plattform, Index, Farbton);
		};
		const FLinearColor Dunkelholz(.22f, .16f, .105f), Moosgruen(.16f, .24f, .19f);
		for (int32 Geraet = 0; Geraet < 2; ++Geraet) {
			const FVector Mitte = TrainOrt(Geraet);
			// Compact wooden work decks make both training stations look installed in the yard.
			Brett(Mitte + FVector(0, 0, -.006), FVector(4.4, 3.25, .040), Dunkelholz);
			for (int32 BrettNr = 0; BrettNr < 12; ++BrettNr) {
				const float Hellig = .86f + .18f * Zf(BrettNr + Geraet * 31); Brett(Mitte + FVector((BrettNr - 5.5) * .35, 0, .015), FVector(.342, 3.03, .020), FLinearColor(.32f, .23f, .15f) * Hellig);
			}
			for (int32 Seite : {-1, 1}) Brett(Mitte + FVector(0, Seite * 1.57, .018), FVector(4.4, .11, .027), Moosgruen);
		}
		// Short stone verge markers frame the two service lanes, with clear openings.
		for (int32 Seite : {-1, 1}) for (int32 Marker = 0; Marker < 16; ++Marker) {
			const float X = 76.f + Marker * 2.85f; if (X > 94 && X < 100) continue;
			Brett(FVector(X, Seite * 46.7f, .018f), FVector(2.45, .085, .022), FLinearColor(.38f, .30f, .20f) * (.93f + .14f * Zf(Marker + 17)));
		}
		Plattform->MarkRenderStateDirty();
	}
	{ // Installed workshop and foundry, linked by a low service lane and two organised storage decks.
		auto* WerkstattBoden=Schar(TEXT("SM_Block"),false); WerkstattBoden->SetRelativeScale3D(FVector(1/W));
		auto Teil=[&](FVector P,FVector Abm,FLinearColor F){const int32 I=WerkstattBoden->AddInstance(FTransform(FRotator::ZeroRotator,P*100,Abm));Setz(WerkstattBoden,I,F);};
		const FVector Schmiede=AktOrt(0), Tisch=AktOrt(1);
        const FLinearColor Stein(.36f,.29f,.22f), Holz(.28f,.185f,.105f), Rand(.43f,.34f,.23f), Weg(.42f,.34f,.25f);
        // Independent, movable station foundations; coordinates authored in metres local to centre.
        for(int32 H=0;H<FKzStand::HandWerkMax;++H){auto* C=Schar(TEXT("SM_Block"),false);C->SetRelativeScale3D(FVector(1/W));C->SetRelativeLocation((H<2?((H&1)?Tisch:Schmiede):FVector(10000,10000,-1000))*100/W);C->SetVisibility(H<2,true);HandStationBoden.Add(C);auto Fliese=[&](FVector P,FVector Abm,FLinearColor F){const int32 I=C->AddInstance(FTransform(FRotator::ZeroRotator,P*100,Abm));Setz(C,I,F);};
        if(!(H&1)){Fliese(FVector(0,0,.001),FVector(5.8,5.8,.009),Stein*.72f);for(int32 X=0;X<8;++X)for(int32 Y=0;Y<8;++Y)Fliese(FVector((X-3.5)*.695,(Y-3.5)*.695,.009),FVector(.665,.665,.013),Stein*(.85f+.25f*Zf(X*19+Y+1)));}
        else{Fliese(FVector(0,0,.001),FVector(5.8,5.8,.008),Holz*.75f);for(int32 J=0;J<16;++J)Fliese(FVector((J-7.5)*.35,0,.009),FVector(.338,5.52,.012),Holz*(.84f+.27f*Zf(J+12)));}
        for(int32 S:{-1,1})Fliese(FVector(0,S*2.83,.012),FVector(5.8,.12,.012),Rand);C->MarkRenderStateDirty();}
        HandStationDaecher.SetNum(FKzStand::HandWerkMax);
        for(int32 Slot=1;Slot<FKzStand::HandWerkMax;Slot+=2){
            if(Netz(TEXT("SM_Art_WorkCanopy"))){auto* Roof=Schar(TEXT("SM_Art_WorkCanopy"));HandStationDaecher[Slot]=Roof;Roof->SetRelativeScale3D(FVector(1/W));Roof->SetRelativeLocation((Slot==1?Tisch:FVector(10000,10000,-1000))*100/W);Roof->SetVisibility(Slot==1,true);const int32 R=Roof->AddInstance(FTransform(FRotator::ZeroRotator,FVector::ZeroVector,FVector(.58,.90,1)));Setz(Roof,R,FLinearColor::White);
                if(Slot==1){HandStationDach=Roof;HandStationDachGeist=Schar(TEXT("SM_Art_WorkCanopy"),false);if(HandStationDachGeist)HandStationDachGeist->SetRelativeScale3D(FVector(1/W));}
                for(float X:{-2.436f,0.f,2.436f})for(float Y:{-2.43f,2.43f}){if(X==0.f&&Y<0.f)continue;FHind H;H.O=FVector2D(Tisch)+FVector2D(X,Y);H.H=FVector2D(.16,.16);H.bWeg=Slot!=1;DachHind[Slot].Add(Hinder.Add(H));}}
            if(HandStationen.IsValidIndex(Slot)&&HandStationen[Slot]){
                auto Zubehoer=[&](const TCHAR* Name,FVector Meter,FRotator Dreh,float Gr){if(UStaticMesh* Mesh=Netz(Name)){auto* C=NewObject<UStaticMeshComponent>(this);C->SetStaticMesh(Mesh);C->SetMobility(EComponentMobility::Movable);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetupAttachment(HandStationen[Slot].Get());C->SetRelativeTransform(FTransform(Dreh,Meter*100,FVector(Gr)));C->ComponentTags.Add(Slot==1?TEXT("PH_WorkbenchProp"):TEXT("PH_ExtraWorkbenchProp"));C->RegisterComponent();C->SetVisibility(Slot==1,true);}};
                Zubehoer(TEXT("SM_PH_Crate"),FVector(-.86,.03,.277),FRotator::ZeroRotator,.70f);Zubehoer(TEXT("SM_PH_WoodHammer"),FVector(-.85,-.31,1.04),FRotator(-90,0,0),1.f);Zubehoer(TEXT("SM_PH_Pipe01"),FVector(.92,-.15,.342),FRotator(-90,0,0),.60f);
            }
        }
        // Keep the factory footprint buildable: lane markings are flush and no physical obstruction.
		Teil(FVector(119.1,0,.003),FVector(2.0,33.6,.01),Weg);
		for(int32 J=-16;J<=16;++J) for(int32 S:{-1,1}) Teil(FVector(119.1+S*1.04,J+.15,.009),FVector(.16,.83,.009),Rand);
		for(int32 S:{-1,1}) {
			Teil(FVector(116.9,16*S,.004),FVector(4.0,2.15,.011),Weg);
			for(int32 I=0;I<3;++I) {
				const float X=88.f+7.7f*I, Y=29.f*S;
				Teil(FVector(X,Y,.004),FVector(6.6,9.1,.009),(S<0?Stein:Holz)*.76f);
				for(int32 K:{-1,1}) Teil(FVector(X,Y+K*4.50f,.010),FVector(6.6,.13,.01),Rand);
			}
		}
		// A quiet cross-yard link toward the tower, interrupted by construction rather than fencing it in.
		for(int32 J=0;J<13;++J) Teil(FVector(72.f+3.4f*J,12,.006),FVector(2.9,.18,.009),Weg*.92f);
		WerkstattBoden->MarkRenderStateDirty();
	}
	{ // Bauzaun an den langen Seiten, zwischendurch offen
		auto* C = Schar(TEXT("SM_G_LZaun")); C->SetRelativeScale3D(FVector(1 / W)); for (int32 S = -1; S < 2; S += 2) for (float X = 74; X < 122; X += 3.05f) { const FVector2D P(X, S * 60.5f); bool bWeg = false; for (const FVector& F : Fest) bWeg |= FVector2D::Distance(FVector2D(F), P) < 2; if (bWeg || (X > 95 && X < 99)) continue; C->AddInstance(FTransform(FRotator(0, 90, 0), FVector(P, .02) * 100)); FHind H; H.O = P; H.G = 90; H.H = FVector2D(.12, 1.5); Hinder.Add(H); } for (int32 I = 0; I < C->GetInstanceCount(); ++I) Setz(C, I, FLinearColor::White);
	}
	RohLagerBau(); Tauben = Schar(TEXT("SM_G_STaube")); Tauben->SetRelativeScale3D(FVector(1 / W)); Tauben->SetBoundsScale(100); Tauben->SetCullDistances(9000, 11000); TArray<FTransform> T; T.Init(FTransform(FQuat::Identity, FVector(0, 0, -900000)), 60); Tauben->AddInstances(T, false); for (int32 I = 0; I < 60; ++I) { const float H = .7f + .6f * Zf(I + 5); Setz(Tauben, I, FLinearColor(H, H, H)); } LagerNr = MAX_uint32;
}
// Was auf dem Baufeld lose herumliegt, macht Maschinen und Baendern Platz
void AKzWelt::Lager(const FKzStand& S, float Dt)
{
	RohLagerAktualisieren(S);
	if (LagerNr != S.NetzNr)
	{
		LagerNr = S.NetzNr; for (FHind& H : Hinder) { if (!H.Zellen.Num()) continue; bool b = false; for (int32 C : H.Zellen) if (S.Band[C] || S.Dampf.Contains(C) || S.MaschineBei(C) > 0 || S.Gesperrt(C % Kz::BX, C / Kz::BX)) { b = true; break; } if (b == H.bWeg) continue; H.bWeg = b; FTransform T; LagerK[H.K]->GetInstanceTransform(H.I, T); T.SetScale3D(FVector(b ? .0001f : 1.f)); LagerK[H.K]->UpdateInstanceTransform(H.I, T, false, true, true); }
	}
	const bool bMi = bMine; Tauben->SetVisibility(!bMi && bLauf); if (!bLauf) return; const FVector2D Ich = FVector2D(Fuesse) / 100;
	if (!bMi) // Tauben picken und fliegen auf, wenn jemand kommt
	{
		static const FVector2D Ort[5] = { { 62, 10 }, { 100, 9 }, { 20, 10 }, { -32, -4 }, { 131, 12 } }; TArray<FTransform> T; for (int32 I = 0; I < 60; ++I)
		{
			const int32 G = I / 12; const float D = (float)FVector2D::Distance(Ich, Ort[G]); if (I % 12 == 0) { if (D < 7 && TaubT[G] > 24) TaubT[G] = 0; TaubT[G] += Dt; } const float A = Zf(I * 3) * 6.28f, R = .6f + 3.2f * Zf(I * 7 + 1); const float Gz = FMath::Floor((Uhr + Zf(I) * 5) / 5), Gf = FMath::Frac((Uhr + Zf(I) * 5) / 5); auto Pl = [&](float N) { return Ort[G] + FVector2D(FMath::Cos(A), FMath::Sin(A)) * R + FVector2D(Zf(I * 11 + (int32)N) - .5, Zf(I * 13 + (int32)N) - .5) * 1.1; };
			const FVector2D P0 = Pl(Gz), P1 = Pl(Gz + 1); const float Ge = Glatt3(FMath::Clamp((Gf - .7f) / .3f, 0.f, 1.f)); FVector P(FMath::Lerp(P0, P1, (double)Ge), .02); const float Yaw = (float)FMath::RadiansToDegrees(FMath::Atan2(P1.Y - P0.Y, P1.X - P0.X)); float Pick = Gf < .7f ? FMath::Max(0.f, FMath::Sin(Uhr * 5 + I)) * 32 : 0, Yw = Yaw, Rol = 0;
			if (TaubT[G] < 24) { const float t = FMath::Max(0.f, TaubT[G] - Zf(I * 5) * .5f), Zu = FMath::Clamp((24 - TaubT[G]) / 4, 0.f, 1.f), W0 = FMath::DegreesToRadians(200 + 90 * Zf(I) + G * 40), Hin = FMath::Min(t * 7, 60.f) * Zu, Ho = FMath::Min(t * 3.4f, 24.f) * Glatt3(Zu); P += FVector(FMath::Cos(W0) * Hin, FMath::Sin(W0) * Hin, Ho); if (t > 0) { Pick = 0; Yw = FMath::RadiansToDegrees(W0) + (Zu < 1 ? 180 : 0); Rol = 28 * FMath::Sin(Uhr * 34 + I); } }
			T.Add(FTransform(FRotator(-Pick, Yw, Rol), P * 100, FVector(1.25f)));
		}
		Tauben->BatchUpdateInstancesTransforms(0, T, false, false, true);
	}
	auto Leut = [&](const FVector& P, float D, float An, int32 Zg, int32 I, float Te = 0, float Ga = 0) { FArbeiter A; A.P = P; A.Dreh = D; A.An = An; A.Zeug = Zg; A.Tempo = Te; A.Gang = Ga; A.Ph = Uhr * (.6f + .14f * Zf(I)) + Zf(I * 9); A.F = Tuch(I); Arbeiter.Add(A); };
	auto Weg = [&](const FVector2D& A, const FVector2D& B, float V, float Ph, int32 Zg, int32 I) { const float L = (float)FVector2D::Distance(A, B), Pau = 3, U = FMath::Fmod(Uhr + Ph * 40, 2 * (L / V + Pau)), H = L / V + Pau; const bool bR = U > H; const float u = bR ? U - H : U, s = FMath::Clamp(u * V, 0.f, L); const FVector2D P = FMath::Lerp(bR ? B : A, bR ? A : B, (double)(s / L)), D = bR ? A - B : B - A; Leut(FVector(P, .02), (float)FMath::RadiansToDegrees(FMath::Atan2(D.Y, D.X)), 0, Zg, I, s > 0 && s < L ? V : 0, s * 1.5f); }; // hin und her, am Ende kurz stehen bleiben
	if (!bMi)
	{
		struct FPl { float X, Y, Z, W; }; static const FPl An[] = { { 104, 49.2f, 90, 0 }, { 111.2f, 48.9f, 90, 3 }, { 98.2f, 50.9f, 90, 0 }, { 85, -49, -90, 3 }, { 108.4f, -47.9f, -90, 0 }, { -12, 18, 90, 0 }, { -3, 18.6f, 90, 1 }, { 7, -20, -90, 0 }, { 15.5f, -18.9f, -90, 3 }, { -14, -19.6f, -90, 7 }, { 117, 54, 90, 7 }, { -40, 13, 90, 0 } }; int32 I = 0; for (const FPl& A : An) { Leut(FVector(A.X, A.Y, .02), A.Z, 1, (int32)A.W, 40 + I); ++I; }
		Weg({ 74, 45.6 }, { 120, 45.6 }, 1.5f, .1f, 0, 60); Weg({ 122, 45.9 }, { 90, 46.1 }, 1.3f, .6f, -1, 61); Weg({ 78, -45.6 }, { 119, -45.6 }, 1.4f, .3f, 3, 62); Weg({ -28, 14 }, { 30, 14 }, 1.4f, .5f, 0, 63); Weg({ 28, -14 }, { -30, -14.5 }, 1.5f, .8f, 7, 64); Weg({ -36, 4 }, { -36, -7 }, 1.2f, .2f, -1, 65); Weg({ 34, -12 }, { 34, 12 }, 1.3f, .7f, 1, 66);
		for (int32 K = 0; K < 3; ++K) Leut(FVector(80.5f + (K - 1) * 1.3f, 46.3f, .02), 90 + (K - 1) * 20, 0, -1, 70 + K);
	}
		// Purchased hand workers stand by the actual movable station, not an unrelated decorative location.
	if(!bMi)for(int32 I=0;I<S.HandStaffCount;++I){const int32 Job=S.HandStaffJob[I],Station=S.HandStaffPlace[I];if(Job<0||!S.HatHandWerk(Station))continue;const bool Forge=!(Station&1);const FRotator RD(0,S.WerkDreh[Station]*90,0);int32 Rank=0;for(int32 J=0;J<I;++J)if(S.HandStaffPlace[J]==Station&&S.HandStaffJob[J]>=0)++Rank;const float Yaw=Forge&&Rank==1?0.f:90.f;const FVector Anchor=Forge?(Rank==1?FVector(-1.75,-.10,.02):FVector(.48,-1.745,.02)):(Rank==0?FVector(1.084,-.897,.02):Rank==1?FVector(0,-1.08,.02):FVector(-1.084,-1.08,.02));const FVector P=S.HandWerkOrt(Station)+RD.RotateVector(Anchor);const float Swing=S.HandStaffSwing[I];Leut(P,RD.Yaw+Yaw,Swing>0?FMath::Clamp(Swing/.12f,0.f,1.f):0.f,Forge?Kz::ZeugZahl:0,130+I,Forge?-1.f:-2.f);Arbeiter.Last().Ph=1.f-FMath::Clamp(Swing/.65f,0.f,1.f);}
	// No decorative NPC pedestrians in the suburb. Only workers hired for actual mine automation appear here.
	int32 WorkerTargets[5];if(bMi)S.MineWorkerTargets(WorkerTargets);
	if (bMi) for (int32 Slot = 0; Slot < FMath::Clamp(S.SkillLevel(Kz::SKMineWorkers),0,5); ++Slot) {
		const int32 ZielNr = WorkerTargets[Slot];
		const bool bVoll = (S.AutoMax() - S.Fuhre[1][0] - S.Fuhre[1][1]).M <= 0;
		if (bVoll || !S.Knollen.IsValidIndex(ZielNr)) { const FVector2D Pause(7.6, -7.5 + Slot * 1.3); Leut(MineO() + FVector(Pause, S.GartenZ(Pause.X, Pause.Y) + .025), 180, 0, -1, 110 + Slot); continue; }
		const auto& Knoten = S.Knollen[ZielNr]; const float SollH = S.GartenZ(Knoten.X, Knoten.Y);
		const float Abstand = FMath::Clamp(Knoten.Gr * .48f + .65f, .72f, 1.2f);
		FVector2D Position(Knoten.X, Knoten.Y), Richtung(1, 0); float Best = 1e9f;
		// Pick a nearby standable spot on the exposed slope, never float in a shaft.
		for (int32 Versuch = 0; Versuch < 8; ++Versuch) {
			const float Winkel = Slot * 2.399963f + ZielNr * .37f + Versuch * PI / 4; const FVector2D Seit(FMath::Cos(Winkel), FMath::Sin(Winkel));
			const FVector2D Kandidat(Knoten.X + Seit.X * Abstand, Knoten.Y + Seit.Y * Abstand);
			const float Fehler = FMath::Abs(S.GartenZ(Kandidat.X, Kandidat.Y) - SollH);
			if (Fehler < Best) { Best = Fehler; Position = Kandidat; Richtung = Seit; }
		}
		const float BodenH = S.GartenZ(Position.X, Position.Y); const float D = FMath::RadiansToDegrees(FMath::Atan2(-Richtung.Y, -Richtung.X));
		Leut(MineO() + FVector(Position, BodenH + .025), D, 1, Kz::ZeugZahl + (S.Frei(Knoten) ? 1 : 0), 110 + Slot);
	}
}
bool AKzWelt::LagerSchieb(FVector2D& P, float R) // haelt Spieler und Ente aus allem heraus, was hier steht
{
	bool b = false; for (const FHind& H : Hinder) { if (H.bWeg || FMath::Abs(P.X - H.O.X) > 8 || FMath::Abs(P.Y - H.O.Y) > 8) continue; const FRotator D(0, H.G, 0); FVector2D L = FVector2D(D.UnrotateVector(FVector(P - H.O, 0))) - H.Mi; const double A = H.H.X + R - FMath::Abs(L.X), C = H.H.Y + R - FMath::Abs(L.Y); if (A <= 0 || C <= 0) continue; if (A < C) L.X += L.X < 0 ? -A : A; else L.Y += L.Y < 0 ? -C : C; P = H.O + FVector2D(D.RotateVector(FVector(L + H.Mi, 0))); b = true; } return b;
}

void AKzWelt::WerkStationen(const FKzStand& S)
{
    for(int32 I=0;I<FKzStand::HandWerkMax;++I){if(WerkAktZelle[I]==S.WerkZelle[I]&&WerkAktDreh[I]==S.WerkDreh[I])continue;const bool Active=S.HatHandWerk(I);const FVector P=S.HandWerkOrt(I);const FRotator D(0,S.WerkDreh[I]*90.f,0);WerkAktZelle[I]=S.WerkZelle[I];WerkAktDreh[I]=S.WerkDreh[I];
        if(HandStationen.IsValidIndex(I)&&HandStationen[I]){HandStationen[I]->SetRelativeLocationAndRotation((P+FVector(0,0,.02))*100/W,FRotator(0,D.Yaw+((I&1)?180.f:0.f),0));HandStationen[I]->SetVisibility(Active,true);}
        if(HandStationBoden.IsValidIndex(I)&&HandStationBoden[I]){HandStationBoden[I]->SetRelativeLocationAndRotation(P*100/W,D);HandStationBoden[I]->SetVisibility(Active,true);}
        if(HandStationDaecher.IsValidIndex(I)&&HandStationDaecher[I]){HandStationDaecher[I]->SetRelativeLocationAndRotation(P*100/W,D);HandStationDaecher[I]->SetVisibility(Active,true);}
        int32 Index=0;for(float X:{-2.436f,0.f,2.436f})for(float Y:{-2.43f,2.43f}){if(X==0.f&&Y<0.f)continue;if(DachHind[I].IsValidIndex(Index)&&Hinder.IsValidIndex(DachHind[I][Index])){auto& H=Hinder[DachHind[I][Index]];H.O=FVector2D(P)+FVector2D(D.RotateVector(FVector(X,Y,0)));H.G=D.Yaw;H.bWeg=!Active;}++Index;}
    }
}
