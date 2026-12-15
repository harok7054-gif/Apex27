#include "ApexGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SOverlay.h"
#include "Core/Screens.h"

namespace
{
FVector ToWorld(apex::Vec V) { return FVector(V.x,V.y,V.z)*100.0; }
FColor Rgb(apex::U C){return FColor((C>>16)&255,(C>>8)&255,C&255,255);}
FLinearColor UiColor(apex::U C,float Alpha=1)
{
    FLinearColor Value=FLinearColor::FromSRGBColor(Rgb(C));
    Value.A=Alpha;
    return Value;
}
FString SavePath(int32 Slot)
{
    return FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("SaveGames"),
        FString::Printf(TEXT("Apex27-%d.sav"),Slot));
}
bool LoadSlot(int32 Index,apex::Save& Dest)
{
    const FString Name=SavePath(Index);
    if(!IFileManager::Get().FileExists(*Name))return false;
    TArray<uint8> Bytes;
    if(IFileManager::Get().FileSize(*Name)==sizeof(apex::Save) &&
       FFileHelper::LoadFileToArray(Bytes,*Name) && Bytes.Num()==sizeof(apex::Save))
        FMemory::Memcpy(&Dest,Bytes.GetData(),sizeof(Dest));
    else Dest.magic=0;
    return true;
}

struct FMeshSection
{
    TArray<FVector> Positions,Normals;
    TArray<FColor> Colors;
    TArray<int32> Indices;
};
struct FMeshSink
{
    TMap<uint32,FMeshSection> Sections;
    bool VertexColor;
    explicit FMeshSink(bool UseVertices) : VertexColor(UseVertices) {}
    void triangle(apex::Vec A,apex::Vec B,apex::Vec C,apex::Vec N,apex::U Color)
    {
        FMeshSection& Slice=Sections.FindOrAdd(VertexColor?0u:Color);
        int32 Base=Slice.Positions.Num();
        float Shade=.63f+.3f*apex::maxf(0,N.z)+.21f*apex::maxf(0,.41f*N.x-.54f*N.y+.86f*N.z);
        FColor Lit=Rgb(apex::tint(Color,Shade));
        const bool Rubber=Color==0x1a1c22||Color==0x20232c||Color==0x10131b||Color==0x1e2029;
        Lit.A=Rubber?191:Color==apex::carbon||Color==apex::black?108:55;
        for(auto V : {A,B,C}){
            Slice.Positions.Add(ToWorld(V));
            Slice.Normals.Add(FVector(N.x,N.y,N.z));
            Slice.Colors.Add(Lit);
        }
        Slice.Indices.Add(Base);Slice.Indices.Add(Base+2);Slice.Indices.Add(Base+1);
        if(!VertexColor){Slice.Indices.Add(Base);Slice.Indices.Add(Base+1);Slice.Indices.Add(Base+2);}
    }
    void upload(UProceduralMeshComponent* Target,UMaterialInterface* Paint,UMaterialInterface* Fallback)
    {
        Target->ClearAllMeshSections();
        int32 Part=0;
        const TArray<FVector2D> UV;
        const TArray<FProcMeshTangent> Tangents;
        for(auto& Pair:Sections){
            FMeshSection& Slice=Pair.Value;
            Target->CreateMeshSection(Part,Slice.Positions,Slice.Indices,Slice.Normals,UV,Slice.Colors,Tangents,false);
            if(Paint)Target->SetMaterial(Part,Paint);
            else if(Fallback){
                UMaterialInstanceDynamic* M=UMaterialInstanceDynamic::Create(Fallback,Target);
                M->SetVectorParameterValue(TEXT("Color"),UiColor(Pair.Key));
                Target->SetMaterial(Part,M);
            }
            ++Part;
        }
    }
};
struct FNativeCanvas
{
    AHUD& H;
    float Scale,X,Y;
    void rect(float Left,float Top,float W,float Height,apex::U Color,float A)
    {
        H.DrawRect(UiColor(Color,A),X+Left*Scale,Y+Top*Scale,W*Scale,Height*Scale);
    }
    void line(float L,float T,float R,float B,float W,apex::U Color,float A)
    {
        H.DrawLine(X+L*Scale,Y+T*Scale,X+R*Scale,Y+B*Scale,UiColor(Color,A),W*Scale);
    }
    void text(const char* S,float Left,float Top,float Size,apex::U Color,int Align,int Style,float MaxWidth)
    {
        if(!*S || !GEngine)return;
        const FString Label=UTF8_TO_TCHAR(S);
        UFont* Font=Style==2?GEngine->GetLargeFont():GEngine->GetMediumFont();
        float W=0,Height=0;
        H.GetTextSize(Label,W,Height,Font,1.f);
        float K=Scale*Size/FMath::Max(1.f,Height);
        if(MaxWidth>0)K=FMath::Min(K,MaxWidth*Scale/FMath::Max(1.f,W));
        float Off=Align==1?.5f:Align==2?1.f:0.f;
        H.DrawText(Label,UiColor(Color),X+Left*Scale-W*K*Off,Y+Top*Scale-Height*K*.5f,Font,K,false);
    }
};
}

struct FApexRuntime
{
    apex::Game Game;
    apex::Layout Layout;
    apex::Fingers Fingers;
    bool WasDown[10]{};
    float Zoom=1,OriginX=0,OriginY=0,Neutral=0;
    int32 Scene=-3,ModelKeys[22]{};
    double Phase=0;
    TSharedPtr<SWidget> Editor;
    TSharedPtr<SEditableTextBox> Input;
    void resize(int32 W,int32 H){
        Zoom=FMath::Max(.01f,FMath::Min(W/1360.f,H/768.f));
        OriginX=(W-1360*Zoom)*.5f;OriginY=(H-768*Zoom)*.5f;
    }
};

AApexGameMode::AApexGameMode()
{
    DefaultPawnClass=nullptr;
    HUDClass=AApexRaceHUD::StaticClass();
}
AApexRaceHUD::AApexRaceHUD()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
}
UProceduralMeshComponent* AApexRaceHUD::NewMesh()
{
    AActor* OwnerActor=GetWorld()->SpawnActor<AActor>();
    UProceduralMeshComponent* Component=NewObject<UProceduralMeshComponent>(OwnerActor);
    OwnerActor->SetRootComponent(Component);
    OwnerActor->AddInstanceComponent(Component);
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCastShadow(false);
    Component->RegisterComponent();
    return Component;
}
void AApexRaceHUD::BeginPlay()
{
    Super::BeginPlay();
    APlayerController* PC=GetOwningPlayerController();
    if(!PC || !PC->IsLocalController())return;
    Run=MakeShared<FApexRuntime>();
    apex::Save A,B;
    bool HasA=LoadSlot(0,A),HasB=LoadSlot(1,B);
    Run->Game.restore(HasA?&A:nullptr,HasB?&B:nullptr);
#if PLATFORM_ANDROID || PLATFORM_IOS
    Run->Game.touch=true;
#endif
    VertexPaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ApexAssets/M_ApexVertex.M_ApexVertex"));
    BodyPaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/ApexAssets/M_ApexBody.M_ApexBody"));
    if(!VertexPaint)BodyPaint=nullptr;
    if(!VertexPaint){
        BasicPaint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    }
    if(!VertexPaint||BodyPaint){
        ADirectionalLight* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
        if(Sun){
            Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
            Sun->SetActorRotation(FRotator(-56,26,0));
            Sun->GetLightComponent()->SetIntensity(5.f);
        }
    }
    LensActor=GetWorld()->SpawnActor<ACameraActor>();
    LensActor->GetCameraComponent()->bConstrainAspectRatio=false;
    PC->SetViewTarget(LensActor);
    PC->bShowMouseCursor=true;
    PC->bEnableTouchEvents=true;
    PC->bEnableClickEvents=true;
    PC->SetInputMode(FInputModeGameAndUI().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
    Venue=NewMesh();
    for(int i=0;i<22;++i){Models.Add(NewMesh());Run->ModelKeys[i]=-1;}
    for(int i=0;i<4;++i)Wheels.Add(NewMesh());
    Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(24000);
    Wave->NumChannels=1;
    Wave->Duration=INDEFINITELY_LOOPING_DURATION;
    Wave->bLooping=false;
    UpdateSound();
    Motor=UGameplayStatics::SpawnSound2D(this,Wave,1.f,1.f,0.f,nullptr,false,false);
    SyncScene();
}
void AApexRaceHUD::FlushProfile()
{
    if(!Run||!Run->Game.dirty)return;
    auto& G=Run->Game;
    G.dirty=false;
    const FString Target=SavePath(G.data.serial&1),Temp=Target+TEXT(".tmp");
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(Target),true);
    TArray<uint8> Bytes;
    Bytes.Append(reinterpret_cast<const uint8*>(&G.data),sizeof(apex::Save));
    if(!FFileHelper::SaveArrayToFile(Bytes,*Temp) || !IFileManager::Get().Move(*Target,*Temp,true,true)){
        G.warning=3;
        UE_LOG(LogTemp,Warning,TEXT("APEX 27: cannot commit %s"),*Target);
    }
}
void AApexRaceHUD::HandleTextEditor()
{
    UGameViewportClient* View=GetWorld()->GetGameViewport();
    if(!View)return;
    if(Run->Game.edit && !Run->Editor.IsValid()){
        TWeakPtr<FApexRuntime> Weak=Run;
        Run->Editor=SNew(SOverlay)
        +SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
        [
            SNew(SBorder).Padding(22)
            [
                SNew(SBox).WidthOverride(385.f).HeightOverride(54.f)
                [
                    SAssignNew(Run->Input,SEditableTextBox)
                    .Text(FText::FromString(UTF8_TO_TCHAR(Run->Game.data.nickname)))
                    .SelectAllTextWhenFocused(true)
                    .OnTextCommitted_Lambda([Weak](const FText& Text,ETextCommit::Type Reason){
                        if(auto P=Weak.Pin()){
                            if(Reason==ETextCommit::OnCleared)P->Game.edit=false;
                            else{
                                FString Name=Text.ToString().TrimStartAndEnd();
                                FTCHARToUTF8 Value(*Name);
                                if(Value.Length()<32)P->Game.nickname(reinterpret_cast<const char*>(Value.Get()));
                                else{P->Game.edit=false;P->Game.flash=2;}
                            }
                        }
                    })
                ]
            ]
        ];
        View->AddViewportWidgetContent(Run->Editor.ToSharedRef(),200);
        FSlateApplication::Get().SetKeyboardFocus(Run->Input,EFocusCause::SetDirectly);
    }else if(!Run->Game.edit&&Run->Editor.IsValid()){
        View->RemoveViewportWidgetContent(Run->Editor.ToSharedRef());
        Run->Editor.Reset();Run->Input.Reset();
        FSlateApplication::Get().SetAllUserFocusToGameViewport();
    }
}
void AApexRaceHUD::ReadControls(float Seconds)
{
    auto& G=Run->Game;
    APlayerController* PC=GetOwningPlayerController();
    int32 W=0,H=0;PC->GetViewportSize(W,H);Run->resize(W,H);
    if(G.edit||Run->Editor.IsValid()){HandleTextEditor();return;}
    auto& L=Run->Layout;
    float MX=0,MY=0;
    if(PC->GetMousePosition(MX,MY)){
        L.mx=(MX-Run->OriginX)/Run->Zoom;L.my=(MY-Run->OriginY)/Run->Zoom;
    }else L.mx=L.my=-1;
    auto Pressed=[PC](const FKey& Key){return PC->WasInputKeyJustPressed(Key);};
    auto Held=[PC](const FKey& Key){return PC->IsInputKeyDown(Key);};
    bool AnyTouch=false;
    auto& F=Run->Fingers;
    for(int i=0;i<10;++i){
        float X=0,Y=0;bool Down=false;
        PC->GetInputTouchState(static_cast<ETouchIndex::Type>(i),X,Y,Down);
        AnyTouch|=Down;
        F.x[i]=(X-Run->OriginX)/Run->Zoom;F.y[i]=(Y-Run->OriginY)/Run->Zoom;
        if(Down&&!Run->WasDown[i]){
            int Action=L.hit(F.x[i],F.y[i]);
            F.down[i]=Action==0;
            if(Action)G.act(Action);
        }
        if(!Down)F.down[i]=false;
        Run->WasDown[i]=Down;
    }
    if(!AnyTouch){
        if(Pressed(EKeys::LeftMouseButton))G.act(L.hit(L.mx,L.my));
        if(G.touch&&Held(EKeys::LeftMouseButton)&&!L.hit(L.mx,L.my)){
            F.x[0]=L.mx;F.y[0]=L.my;F.down[0]=true;
        }
    }
    if(Pressed(EKeys::Escape)||Pressed(EKeys::Tab)){
        if(G.page==apex::Driving)G.act(apex::Pause);
        else if(G.page==apex::Paused)G.act(apex::Resume);
        else if(G.page==apex::Records||G.page==apex::Standings||G.page==apex::Settings)G.act(apex::Back);
        else G.act(apex::Menu);
    }else if(Pressed(EKeys::Enter)){
        if(G.page==apex::Setup)G.act(apex::Begin);
        else if(G.page==apex::Paused)G.act(apex::Resume);
        else if(G.page==apex::Result)G.act(G.opt().mode==apex::Attack?apex::Retry:apex::Menu);
    }
    if(G.page==apex::Setup){
        if(Pressed(EKeys::One))G.act(apex::Mode0);
        if(Pressed(EKeys::Two))G.act(apex::Mode1);
        if(Pressed(EKeys::Three))G.act(apex::Mode2);
        if(Pressed(EKeys::Left))G.act(apex::TrackChoice);
        if(Pressed(EKeys::Right))G.act(apex::TrackChoice+1);
    }else if(G.page==apex::Driving){
        if(Pressed(EKeys::P))G.act(apex::TogglePit);
        if(Pressed(EKeys::T))G.act(apex::TyrePlan);
        if(Pressed(EKeys::C))G.act(apex::Camera);
    }
    if(Pressed(EKeys::R)&&(G.page==apex::Driving||G.page==apex::Paused||
       (G.page==apex::Result&&G.opt().mode==apex::Attack)))G.act(apex::Retry);
    FVector Tilt,Rate,Gravity,Acceleration;
    PC->GetInputMotionState(Tilt,Rate,Gravity,Acceleration);
    float Angle=Gravity.IsNearlyZero()?float(Tilt.Y):float(Gravity.GetSafeNormal().X);
    if(G.calibrate){Run->Neutral=Angle;G.calibrate=false;}
    apex::Command Cmd=F.read(G.opt().control,apex::sat((Angle-Run->Neutral)*2.55f,-1,1));
    if(Held(EKeys::W)||Held(EKeys::Up))Cmd.throttle=1;
    if(Held(EKeys::S)||Held(EKeys::Down))Cmd.brake=1;
    if(Held(EKeys::A)||Held(EKeys::Left))Cmd.steer=-1;
    if(Held(EKeys::D)||Held(EKeys::Right))Cmd.steer=1;
    Cmd.boost|=Held(EKeys::SpaceBar)||Held(EKeys::LeftShift);
    if(G.openLobby){
        G.openLobby=false;
        FPlatformProcess::LaunchURL(G.opt().ko?TEXT("https://harok7054-gif.github.io/Apex27/?pvp=1&lang=ko"):
            TEXT("https://harok7054-gif.github.io/Apex27/?pvp=1&lang=en"),nullptr,nullptr);
    }
    G.tick(Seconds,Cmd);
    HandleTextEditor();
}
void AApexRaceHUD::SyncScene()
{
    auto& G=Run->Game;
    const auto& R=G.race;
    bool Studio=apex::showroom(G);
    int Key=Studio?-1:R.track.id;
    if(Run->Scene!=Key){
        FMeshSink Sink(VertexPaint!=nullptr);apex::World<FMeshSink> Builder(Sink);
        if(Studio)Builder.studio();
        else{
            Builder.trackMesh(R.track);
            Builder.basis=apex::orient({0,0,0},{1,0,0});
            bool Night=R.track.info().theme==1;
            Builder.box({0,0,850},{11200,11200,5400},Night?0x203653:0x80abd1);
        }
        Sink.upload(Venue,VertexPaint,BasicPaint);Run->Scene=Key;
    }
    for(int i=0;i<Models.Num();++i){
        UProceduralMeshComponent* Component=Models[i];
        bool Visible=i<(Studio?1:R.count);
        if(Component->IsVisible()!=Visible)Component->SetVisibility(Visible);
        if(!Visible)continue;
        const auto& Car=R.cars[i];
        int Id=Studio?G.opt().driverId:Car.id;
        int Tyre=Studio?G.opt().tyre:Car.tyre;
        if(Run->ModelKeys[i]!=Id*3+Tyre){
            FMeshSink Sink(VertexPaint!=nullptr);apex::World<FMeshSink> Builder(Sink);
            Builder.buildCar(Id,Tyre,i==0,i!=0);Sink.upload(Component,BodyPaint?BodyPaint.Get():VertexPaint.Get(),BasicPaint);
            if(i==0)for(int j=0;j<4;++j){
                FMeshSink TireSink(VertexPaint!=nullptr);
                apex::World<FMeshSink> TireBuilder(TireSink);
                TireBuilder.separateWheel(j,Tyre);
                TireSink.upload(Wheels[j],BodyPaint?BodyPaint.Get():VertexPaint.Get(),BasicPaint);
            }
            Run->ModelKeys[i]=Id*3+Tyre;
        }
        auto Pose=Studio?apex::orient({0,0,0},{1,0,0}):apex::vehiclePose(R.track,Car);
        if(i==0){
            for(int j=0;j<4;++j){
                auto WheelPose=apex::wheelPose(Pose,j,Car,Studio);
                Wheels[j]->SetWorldLocationAndRotation(ToWorld(WheelPose.pos),
                    FRotationMatrix::MakeFromXZ(ToWorld(WheelPose.forward),ToWorld(WheelPose.up)).Rotator());
            }
            if(!Studio)Pose=apex::suspended(Pose,Car);
        }
        Component->SetWorldLocationAndRotation(ToWorld(Pose.pos),
            FRotationMatrix::MakeFromXZ(ToWorld(Pose.forward),ToWorld(Pose.up)).Rotator());
    }
    const auto Lens=apex::cameraFor(G);
    LensActor->SetActorLocationAndRotation(ToWorld(Lens.eye),ToWorld(Lens.focus-Lens.eye).Rotation());
    LensActor->GetCameraComponent()->SetFieldOfView(Lens.hfov);
}
void AApexRaceHUD::UpdateSound()
{
    if(!Wave||Wave->GetAvailableAudioByteCount()>3900)return;
    const auto& G=Run->Game;
    const auto& Car=G.race.cars[0];
    const float Gain=G.opt().sound&&G.page==apex::Driving?(Car.boosting?1700.f:1150.f):0;
    const float Inc=apex::tau*FMath::Max(80.f,Car.rpm*.025f)/24000.f;
    int16 Samples[2400];
    for(int16& Value:Samples){
        float P=float(Run->Phase);
        Value=int16(Gain*(apex::sn(P)+.59f*apex::sn(P*2)+.41f*apex::sn(P*3)));
        Run->Phase+=Inc;if(Run->Phase>=apex::tau)Run->Phase-=apex::tau;
    }
    Wave->QueueAudio(reinterpret_cast<uint8*>(Samples),sizeof(Samples));
}
void AApexRaceHUD::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Run||!GetOwningPlayerController())return;
    ReadControls(DeltaSeconds);SyncScene();UpdateSound();FlushProfile();
}
void AApexRaceHUD::DrawHUD()
{
    Super::DrawHUD();
    if(!Run||!Canvas)return;
    Run->resize(Canvas->SizeX,Canvas->SizeY);
    FNativeCanvas Surface{*this,Run->Zoom,Run->OriginX,Run->OriginY};
    apex::Screens<FNativeCanvas>{Run->Game,Run->Layout,Surface}.display();
}
void AApexRaceHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    FlushProfile();
    if(Run&&Run->Editor.IsValid()&&GetWorld()->GetGameViewport())
        GetWorld()->GetGameViewport()->RemoveViewportWidgetContent(Run->Editor.ToSharedRef());
    if(Motor)Motor->Stop();
    Run.Reset();
    Super::EndPlay(EndPlayReason);
}
