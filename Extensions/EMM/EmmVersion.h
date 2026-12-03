#pragma once
#include "../../UeApi/Engine.h"
/*
EMM's API versions and the manifest a mod that uses EMM ships (API.md "Versions").

EMM publishes two APIs, each with its own Major.Minor:
- Core: the base classes and services (ActorBase, IMod, StateBase, the registries, EmmApi, ModSave, the Logger,
  AssetManager, Savegame and Network interfaces, the monitors), so any change to ActorBase is a Core change.
- Hub: the hub and its widgets (IHubPlugin, IHudWidgets, IHubLook, the Widget service, _Shared/WidgetComponents,
  the UI materials and fonts).
Major goes up when a release removes or changes anything a mod may use (a function gone or renamed, a parameter
added, dropped or retyped, a class, struct or enum moved or laid out anew); Minor when it only adds. A mod built
against an API's Major.Minor runs on an EMM of the same Major whose Minor is at least its own.

A mod that uses EMM has no InitCave or InitSpacerig: the game would load and spawn those before anything could check
them. It ships one class named EmmManifest instead, a child of ModManifest that names nothing else hard:

    class EmmManifest : public Api::ModManifest {
    public:
        EmmManifest() {
            ModName = "MyMod";
            Apis = {"Core", "Hub"};
            Majors = {CoreMajor, HubMajor};
            Minors = {CoreMinor, HubMinor};
            SpaceRig = {"/Game/MyMod/MyMod.MyMod_C"};   // spawned by EMM where InitSpacerig was, InitCave's in Cave
        }
    };

The numbers are this header's where the mod is compiled, so a pak declares the versions it was built with. EMM finds
every EmmManifest in the asset registry and loads it (it imports only ModManifest and the engine), compares each API,
and only then loads and spawns the soft paths. A refused mod is logged, listed in the hub, and none of its folders is
loaded (its manifest's, its entries', Folders). bpbuild refuses to pack a mod that imports EMM without a manifest
that names every API it uses (mods.yaml `manifest` on ElytrasModManager).

ModManifest and EmmVersion are frozen: their paths (/Game/_ElytrasMods/Api/...), names, members and Admitted's
signature never change, so a manifest of any version loads. Only the numbers do.
*/
namespace Api {

class ModManifest : public UObject {
public:
    UE_CLASS("/Game/_ElytrasMods/Api/ModManifest", "ModManifest_C");
    static constexpr int32 CoreMajor = 1;
    static constexpr int32 CoreMinor = 0;
    static constexpr int32 HubMajor = 1;
    static constexpr int32 HubMinor = 0;
    FString ModName;                          // in the log and the hub; the manifest's folder when empty
    TArray<FName> Apis;                       // each API the mod uses, by name
    TArray<int32> Majors;                     // its Major and Minor as built, in Apis' order
    TArray<int32> Minors;
    TArray<TSoftClassPtr<AActor>> SpaceRig;   // what EMM spawns on the Space Rig, once admitted
    TArray<TSoftClassPtr<AActor>> Cave;       // and in a mission
    TArray<FString> Folders;                  // more package folders of the mod's, left unloaded when it is refused
};

class EmmVersion : public UBlueprintFunctionLibrary {
public:
    UE_CLASS("/Game/_ElytrasMods/Api/EmmVersion", "EmmVersion_C");
    /* Whether Mod's mod was admitted: false when its class lies in a folder of a refused manifest. For a mod whose
       code something other than EMM starts (EEE's CD2 module, which CD2 loads): its first call, returning when false. */
    static bool Admitted(UObject* Mod);
};

}   // namespace Api
