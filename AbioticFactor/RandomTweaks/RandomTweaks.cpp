#include "RandomTweaks.hpp"

#include <DynamicOutput/DynamicOutput.hpp>
#include <Constructs/Loop.hpp>
#include <Unreal/UObjectGlobals.hpp>
#include <Unreal/FSoftObjectPath.hpp>
#include <Unreal/Engine/UDataTable.hpp>
#include <Unreal/CoreUObject/UObject/Class.hpp>
#include <Unreal/CoreUObject/UObject/UnrealType.hpp>
#include <Unreal/UnrealCoreStructs.hpp>
#include <Unreal/NameTypes.hpp>
#include <Unreal/FWeakObjectPtr.hpp>
#include <Unreal/Core/Containers/Array.hpp>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>

using namespace RC::Unreal;

static const wchar_t* kPlayerClassPath =
    L"/Game/Blueprints/Characters/Abiotic_PlayerCharacter.Abiotic_PlayerCharacter_C";
static const wchar_t* kBeginPlayPath =
    L"/Game/Blueprints/Characters/Abiotic_PlayerCharacter.Abiotic_PlayerCharacter_C:ReceiveBeginPlay";
static const wchar_t* kProcessDamagePath =
    L"/Game/Blueprints/Characters/Abiotic_Character_ParentBP.Abiotic_Character_ParentBP_C:ProcessDamage";
static const wchar_t* kIsInventorySlotEmptyPath =
    L"/Game/Blueprints/Characters/Abiotic_InventoryComponent.Abiotic_InventoryComponent_C:IsInventorySlotEmpty";
static const wchar_t* kShelfClassPath =
    L"/Game/Blueprints/DeployedObjects/Furniture/Deployed_WishingShelf.Deployed_WishingShelf_C";
static const wchar_t* kWishingShelfItemsTablePath =
    L"/Game/Blueprints/DataTables/DT_WishingShelfItems.DT_WishingShelfItems";
static const wchar_t* kUpdateGearVisualPath =
    L"/Game/Blueprints/Characters/Abiotic_PlayerCharacter.Abiotic_PlayerCharacter_C:Update Gear Visual Status";
static const wchar_t* kUpdateFPMeshVisibilityPath =
    L"/Game/Blueprints/Characters/Abiotic_PlayerCharacter.Abiotic_PlayerCharacter_C:UpdateFPMeshVisibility";
static const wchar_t* kTrinketClassPath =
    L"/Game/Blueprints/Items/Gear/Gear_Trinket_ParentBP.Gear_Trinket_ParentBP_C";
static const wchar_t* kStartAttachTrinketPath =
    L"/Game/Blueprints/Items/Gear/Gear_Trinket_ParentBP.Gear_Trinket_ParentBP_C:StartAttachTrinket";
static const wchar_t* kTransmogSlotClassPath =
    L"/Game/Blueprints/Widgets/Inventory/W_TransmogItemSlot.W_TransmogItemSlot_C";
static const wchar_t* kTransmogSlotEmptyClickPath =
    L"/Game/Blueprints/Widgets/Inventory/W_TransmogItemSlot.W_TransmogItemSlot_C:OnEmptySlotClicked";
static constexpr double kNightLightZ = 1000.2581;
// Transmog arrays are indexed by (slot - 3).
static constexpr uint8_t kSuitSlot = 8;
static constexpr uint8_t kBackpackSlot = 6;
static constexpr int32_t kBackpackTransmogIndex = kBackpackSlot - 3;
static constexpr int32_t kSuitTransmogIndex = kSuitSlot - 3;

static TweakConfig g_config{};
static UClass* g_playerClass = nullptr;

struct ShelfCache {
    FWeakObjectPtr stocking;
    FWeakObjectPtr shelf;
};
static std::vector<ShelfCache> g_shelfCache;

static void log(const std::wstring& msg) {
    if (g_config.debugLogging) {
        RC::Output::send<RC::LogLevel::Verbose>(STR("[RandomTweaks] {}\n"), msg.c_str());
    }
}

static void setScalarProp(UObject* obj, const wchar_t* name, double value) {
    if (!obj) {
        return;
    }
    FProperty* prop = obj->GetPropertyByNameInChain(name);
    if (!prop) {
        return;
    }
    if (auto* f = CastField<FFloatProperty>(prop)) {
        f->SetPropertyValueInContainer(obj, static_cast<float>(value));
    } else if (auto* d = CastField<FDoubleProperty>(prop)) {
        d->SetPropertyValueInContainer(obj, value);
    } else if (auto* i = CastField<FIntProperty>(prop)) {
        i->SetPropertyValueInContainer(obj, static_cast<int32_t>(value));
    }
}

static void applyTweaksToObject(UObject* obj) {
    if (!obj) {
        return;
    }
    const TweakConfig& c = g_config;
    if (c.walkSpeed) {
        setScalarProp(obj, STR("BaseWalkSpeed"), *c.walkSpeed);
        setScalarProp(obj, STR("CurrentWalkSpeed"), *c.walkSpeed);
    }
    if (c.sprintSpeed) {
        setScalarProp(obj, STR("BaseSprintSpeed"), *c.sprintSpeed);
    }
    if (c.staminaDrainRate) {
        setScalarProp(obj, STR("Stamina_DrainRate"), *c.staminaDrainRate);
    }
    if (c.staminaRegainRate) {
        setScalarProp(obj, STR("Stamina_RegainRate"), *c.staminaRegainRate);
    }
    if (c.interactionRange) {
        setScalarProp(obj, STR("InteractionRange"), *c.interactionRange);
    }
    if (c.ladderClimbSpeed) {
        setScalarProp(obj, STR("LadderClimbSpeed"), *c.ladderClimbSpeed);
    }
    if (c.jumpHeight) {
        setScalarProp(obj, STR("CurrentJumpHeight"), *c.jumpHeight);
    }
    if (c.lightIntensity) {
        setScalarProp(obj, STR("Light_DefaultIntensity"), *c.lightIntensity);
    }
    if (c.lanternIntensity) {
        setScalarProp(obj, STR("Lantern_DefaultIntensity"), *c.lanternIntensity);
    }
    if (c.disableWatchLight) {
        if (auto* ptr = obj->GetValuePtrByPropertyNameInChain(STR("WristwatchPointLightLocation"))) {
            FVector::SetZ_Internal(*static_cast<FVector*>(ptr), kNightLightZ);
        }
    }
}

static void refreshLivePlayer(UObject* player) {
    if (!player) {
        return;
    }
    if (auto* fn = player->GetFunctionByNameInChain(STR("LocalUpdateWalkSpeed"))) {
        player->ProcessEvent(fn, nullptr);
    }
    if (auto* fn = player->GetFunctionByNameInChain(STR("LocalUpdateJumpHeight"))) {
        player->ProcessEvent(fn, nullptr);
    }
}

static UObject* getObjectParam(UnrealScriptFunctionCallableContext& Ctx, const wchar_t* name) {
    UFunction* fn = Ctx.TheStack.Node();
    if (!fn) {
        return nullptr;
    }
    for (FProperty* prop : TFieldRange<FProperty>(fn, EFieldIterationFlags::IncludeDeprecated)) {
        if (prop->GetName() != name) {
            continue;
        }
        auto* objProp = CastField<FObjectPropertyBase>(prop);
        if (!objProp) {
            return nullptr;
        }
        return objProp->GetObjectPropertyValue(prop->ContainerPtrToValuePtr<void>(Ctx.TheStack.Locals()));
    }
    return nullptr;
}

static UObject* getObjectProperty(UObject* obj, const wchar_t* name) {
    if (!obj) {
        return nullptr;
    }
    FProperty* prop = obj->GetPropertyByNameInChain(name);
    auto* objProp = CastField<FObjectPropertyBase>(prop);
    if (!objProp) {
        return nullptr;
    }
    return objProp->GetObjectPropertyValue(prop->ContainerPtrToValuePtr<void>(obj));
}

// Mirror of the game's FAbioticInventoryItemSlot, checked against reflection by itemLayout().
struct FAbioticSlotRowHandle {
    void* VTable; // polymorphic: a vtable pointer, not a UDataTable*
    FName RowName;
};
struct FAbioticSlotChangeable {
    char AssetID[0x10];
    double CurrentItemDurability;
    double MaxItemDurability;
    int32_t CurrentStack;
    char Rest[0x88 - 0x24];
};
struct FAbioticSlotView {
    FAbioticSlotRowHandle ItemDataTable;
    FAbioticSlotChangeable Changeable;
};
static_assert(sizeof(FAbioticSlotRowHandle) == 0x10, "row handle size");
static_assert(sizeof(FAbioticSlotChangeable) == 0x88, "changeable size");
static_assert(offsetof(FAbioticSlotChangeable, CurrentStack) == 0x20, "CurrentStack offset");
static_assert(sizeof(FAbioticSlotView) == 0x98, "slot size");

static int32_t structFieldOffset(UStruct* owner, const wchar_t* name) {
    if (!owner) {
        return -1;
    }
    for (FProperty* prop : TFieldRange<FProperty>(owner, EFieldIterationFlags::IncludeSuper)) {
        if (prop->GetName() == name) {
            return prop->GetOffset_ForInternal();
        }
    }
    return -1;
}

struct ItemLayout {
    bool resolved = false;
    bool slotMirrorValid = false;
    int32_t rowStackSize = -1;
};
static ItemLayout g_itemLayout;

static const ItemLayout& itemLayout() {
    if (g_itemLayout.resolved) {
        return g_itemLayout;
    }
    auto* slot = UObjectGlobals::StaticFindObject<UScriptStruct*>(
        nullptr, nullptr, STR("/Script/AbioticFactor.AbioticInventoryItemSlot"));
    auto* changeable = UObjectGlobals::StaticFindObject<UScriptStruct*>(
        nullptr, nullptr, STR("/Script/AbioticFactor.AbioticInventoryChangeableData"));
    auto* row = UObjectGlobals::StaticFindObject<UScriptStruct*>(
        nullptr, nullptr, STR("/Script/AbioticFactor.AbioticInventoryItem"));
    if (!slot || !changeable || !row) {
        return g_itemLayout;
    }
    g_itemLayout.resolved = true;
    g_itemLayout.rowStackSize = structFieldOffset(row, STR("StackSize"));
    g_itemLayout.slotMirrorValid =
        slot->GetStructureSize() == static_cast<int32_t>(sizeof(FAbioticSlotView)) &&
        structFieldOffset(slot, STR("ChangeableData")) == static_cast<int32_t>(offsetof(FAbioticSlotView, Changeable)) &&
        changeable->GetStructureSize() == static_cast<int32_t>(sizeof(FAbioticSlotChangeable)) &&
        structFieldOffset(changeable, STR("CurrentStack")) == static_cast<int32_t>(offsetof(FAbioticSlotChangeable, CurrentStack));
    if (!g_itemLayout.slotMirrorValid || g_itemLayout.rowStackSize < 0) {
        RC::Output::send<RC::LogLevel::Error>(
            STR("[RandomTweaks] Inventory slot layout changed (game update?); Wishing Shelf top-up disabled\n"));
    }
    return g_itemLayout;
}

static int32_t getMaxStack(const FAbioticSlotView& slot) {
    const ItemLayout& layout = itemLayout();
    if (layout.rowStackSize < 0 || slot.ItemDataTable.RowName.IsNone()) {
        return 0;
    }
    auto* dt = UObjectGlobals::StaticFindObject<UDataTable*>(
        nullptr, nullptr, STR("/Game/Blueprints/Items/ItemTable_Global.ItemTable_Global"));
    if (!dt) {
        return 0;
    }
    if (uint8_t* row = dt->FindRowUnchecked(slot.ItemDataTable.RowName)) {
        return *reinterpret_cast<int32_t*>(row + layout.rowStackSize);
    }
    return 0;
}

struct WishingShelfStatsOffsets {
    int32_t quantityMin = -1;
    int32_t quantityMax = -1;
    int32_t requiredFlag = -1;
};
static const WishingShelfStatsOffsets& getWishingShelfStatsOffsets(UDataTable* dt) {
    static UDataTable* cachedTable = nullptr;
    static WishingShelfStatsOffsets cached;
    if (cachedTable == dt) {
        return cached;
    }
    cached = {};
    cachedTable = dt;
    if (UScriptStruct* rowStruct = dt->GetRowStruct()) {
        for (FProperty* prop : TFieldRange<FProperty>(rowStruct, EFieldIterationFlags::IncludeDeprecated)) {
            std::wstring name = prop->GetName();
            if (name.find(L"QuantityMin") == 0) {
                cached.quantityMin = prop->GetOffset_ForInternal();
            } else if (name.find(L"QuantityMax") == 0) {
                cached.quantityMax = prop->GetOffset_ForInternal();
            } else if (name.find(L"RequiredFlag") == 0) {
                cached.requiredFlag = prop->GetOffset_ForInternal();
            }
        }
    }
    return cached;
}

static UObject* getWorldFlagSubsystem() {
    static FWeakObjectPtr s_cached;
    if (UObject* cached = s_cached.Get()) {
        return cached;
    }
    UObject* found = nullptr;
    UObjectGlobals::ForEachUObject([&](UObject* obj, int32_t, int32_t) -> RC::LoopAction {
        if (obj->GetClassPrivate()->GetPathName().find(L"WorldFlagSubsystem") != std::wstring::npos &&
            !obj->HasAnyFlags(RF_ClassDefaultObject)) {
            found = obj;
            return RC::LoopAction::Break;
        }
        return RC::LoopAction::Continue;
    });
    s_cached = FWeakObjectPtr(found);
    return found;
}

static bool worldHasFlag(UObject* worldContext, const uint8_t* flagHandle) {
    UObject* subsystem = getWorldFlagSubsystem();
    if (!subsystem || !flagHandle) {
        return false;
    }
    UFunction* fn = subsystem->GetFunctionByNameInChain(STR("HasWorldFlag"));
    if (!fn) {
        return false;
    }
    std::vector<uint8_t> params(fn->GetStructureSize());
    for (FProperty* prop : TFieldRange<FProperty>(fn, EFieldIterationFlags::IncludeDeprecated)) {
        void* at = params.data() + prop->GetOffset_ForInternal();
        std::wstring name = prop->GetName();
        if (name == L"WorldContextObject") {
            if (auto* objProp = CastField<FObjectPropertyBase>(prop)) {
                objProp->SetObjectPropertyValue(at, worldContext);
            }
        } else if (name == L"WorldFlag") {
            std::memcpy(at, flagHandle, static_cast<size_t>(prop->GetElementSize()));
        } else if (name == L"ReturnValue") {
            auto* b = reinterpret_cast<bool*>(at);
            *b = false;
        }
    }
    subsystem->ProcessEvent(fn, params.data());
    for (FProperty* prop : TFieldRange<FProperty>(fn, EFieldIterationFlags::IncludeDeprecated)) {
        if (prop->GetName() == L"ReturnValue") {
            return *reinterpret_cast<bool*>(params.data() + prop->GetOffset_ForInternal());
        }
    }
    return false;
}

static int32_t getWishAmount(UObject* worldContext, FName rowName) {
    UDataTable* dt = UObjectGlobals::StaticFindObject<UDataTable*>(nullptr, nullptr, kWishingShelfItemsTablePath);
    if (!dt) {
        return 1;
    }
    uint8_t* row = dt->FindRowUnchecked(rowName);
    if (!row) {
        return 1;
    }
    const WishingShelfStatsOffsets& offs = getWishingShelfStatsOffsets(dt);
    if (offs.requiredFlag >= 0) {
        // +0x08: FRowHandle::RowName
        FName flagRow = *reinterpret_cast<FName*>(row + offs.requiredFlag + 0x08);
        if (!flagRow.IsNone() && !worldHasFlag(worldContext, row + offs.requiredFlag)) {
            return 0;
        }
    }
    if (offs.quantityMin < 0 || offs.quantityMax < 0) {
        return 1;
    }
    int32_t min = *reinterpret_cast<int32_t*>(row + offs.quantityMin);
    int32_t max = *reinterpret_cast<int32_t*>(row + offs.quantityMax);
    if (max <= min) {
        return min;
    }
    static std::mt19937 rng{std::random_device{}()};
    return min + static_cast<int32_t>(rng() % static_cast<uint32_t>(max - min + 1));
}

static FName getSlotRowName(UObject* inventory, int32_t index) {
    if (!inventory || index < 0) {
        return {};
    }
    FProperty* arrProp = inventory->GetPropertyByNameInChain(STR("CurrentInventory"));
    auto* arr = CastField<FArrayProperty>(arrProp);
    if (!arr) {
        return {};
    }
    const auto* slots = reinterpret_cast<const TArray<FAbioticSlotView>*>(
        arrProp->ContainerPtrToValuePtr<void>(inventory));
    if (index >= slots->Num()) {
        return {};
    }
    return (*slots)[index].ItemDataTable.RowName;
}

static UObject* readStocking(UObject* shelf) {
    if (!shelf) {
        return nullptr;
    }
    FProperty* prop = shelf->GetPropertyByNameInChain(STR("StockingContainer"));
    auto* objProp = CastField<FObjectPropertyBase>(prop);
    if (!objProp) {
        return nullptr;
    }
    return objProp->GetObjectPropertyValue(prop->ContainerPtrToValuePtr<void>(shelf));
}

static UObject* scanShelfFor(UObject* stocking) {
    UClass* shelfClass = UObjectGlobals::StaticFindObject<UClass*>(nullptr, nullptr, kShelfClassPath);
    if (!shelfClass) {
        return nullptr;
    }
    UObject* found = nullptr;
    UObjectGlobals::ForEachUObject([&](UObject* obj, int32_t, int32_t) -> RC::LoopAction {
        if (obj->IsA(shelfClass) && readStocking(obj) == stocking) {
            found = obj;
            return RC::LoopAction::Break;
        }
        return RC::LoopAction::Continue;
    });
    return found;
}

static UObject* getShelfFor(UObject* stocking) {
    std::erase_if(g_shelfCache, [](const ShelfCache& e) { return !e.stocking.Get(); });
    for (auto& entry : g_shelfCache) {
        if (entry.stocking.Get() != stocking) {
            continue;
        }
        if (UObject* shelf = entry.shelf.Get(); shelf && readStocking(shelf) == stocking) {
            return shelf;
        }
        UObject* shelf = scanShelfFor(stocking);
        entry.shelf = FWeakObjectPtr(shelf);
        return shelf;
    }
    UObject* shelf = scanShelfFor(stocking);
    g_shelfCache.push_back({FWeakObjectPtr(stocking), FWeakObjectPtr(shelf)});
    return shelf;
}

static void pre_ProcessDamage(UnrealScriptFunctionCallableContext& Ctx, void*) {
    if (!g_config.instantButcher) {
        return;
    }
    UObject* damageType = getObjectParam(Ctx, L"DamageType");
    if (!damageType) {
        return;
    }
    if (FProperty* prop = damageType->GetPropertyByNameInChain(STR("InstantGibType"))) {
        if (auto* b = CastField<FBoolProperty>(prop)) {
            b->SetPropertyValueInContainer(damageType, true);
        }
    }
}

static void pre_ReceiveBeginPlay(UnrealScriptFunctionCallableContext& Ctx, void*) {
    applyTweaksToObject(Ctx.Context);
    refreshLivePlayer(Ctx.Context);
}

static void post_LocalUpdateWalkSpeed(UnrealScriptFunctionCallableContext& Ctx, void*) {
    applyTweaksToObject(Ctx.Context);
}

static void post_LocalUpdateJumpHeight(UnrealScriptFunctionCallableContext& Ctx, void*) {
    applyTweaksToObject(Ctx.Context);
}

static int32_t getIntParam(UnrealScriptFunctionCallableContext& Ctx, const wchar_t* name) {
    UFunction* fn = Ctx.TheStack.Node();
    if (!fn) {
        return -1;
    }
    for (FProperty* prop : TFieldRange<FProperty>(fn, EFieldIterationFlags::IncludeDeprecated)) {
        if (prop->GetName() != name) {
            continue;
        }
        auto* intProp = CastField<FIntProperty>(prop);
        if (!intProp) {
            return -1;
        }
        return intProp->GetPropertyValue(prop->ContainerPtrToValuePtr<int32_t>(Ctx.TheStack.Locals()));
    }
    return -1;
}

// TrySpawnGifts isn't loadable at boot, so it can't be hooked directly.
static bool calledFromTrySpawnGifts(UnrealScriptFunctionCallableContext& Ctx) {
    for (FFrame* frame = &Ctx.TheStack; frame; frame = frame->PreviousFrame()) {
        UFunction* node = frame->Node();
        if (node && node->GetName() == L"TrySpawnGifts") {
            return true;
        }
    }
    return false;
}

static void refreshInventory(UObject* inventory) {
    if (!inventory) {
        return;
    }
    if (auto* fn = inventory->GetFunctionByNameInChain(STR("OnRep_CurrentInventory"))) {
        inventory->ProcessEvent(fn, nullptr);
    }
}

static void post_IsInventorySlotEmpty(UnrealScriptFunctionCallableContext& Ctx, void*) {
    if (!g_config.wishingShelfTopUp || !Ctx.Context || !calledFromTrySpawnGifts(Ctx)) {
        return;
    }
    if (!itemLayout().slotMirrorValid) {
        return;
    }

    UObject* stocking = Ctx.Context->GetOuterPrivate();
    if (!stocking) {
        return;
    }
    if (stocking->GetClassPrivate()->GetPathName().find(L"WishingShelfStocking") == std::wstring::npos) {
        return;
    }

    int32_t index = getIntParam(Ctx, L"Index");
    if (index < 0) {
        return;
    }

    UObject* shelf = getShelfFor(stocking);
    if (!shelf) {
        return;
    }
    UObject* shelfInv = nullptr;
    if (FProperty* prop = shelf->GetPropertyByNameInChain(STR("ContainerInventory"))) {
        if (auto* objProp = CastField<FObjectPropertyBase>(prop)) {
            shelfInv = objProp->GetObjectPropertyValue(prop->ContainerPtrToValuePtr<void>(shelf));
        }
    }
    if (!shelfInv) {
        return;
    }
    FName shelfRow = getSlotRowName(shelfInv, index);
    if (shelfRow.IsNone()) {
        return;
    }

    FProperty* arrProp = Ctx.Context->GetPropertyByNameInChain(STR("CurrentInventory"));
    auto* arr = CastField<FArrayProperty>(arrProp);
    if (!arr) {
        return;
    }
    auto* slots = reinterpret_cast<TArray<FAbioticSlotView>*>(
        arrProp->ContainerPtrToValuePtr<void>(Ctx.Context));
    if (index >= slots->Num()) {
        return;
    }
    FAbioticSlotView& slot = (*slots)[index];
    if (slot.ItemDataTable.RowName != shelfRow) {
        return;
    }

    int32_t amount = getWishAmount(Ctx.Context, shelfRow);
    if (amount <= 0) {
        return;
    }
    int32_t maxStack = getMaxStack(slot);
    if (maxStack > 0 && slot.Changeable.CurrentStack >= maxStack) {
        return;
    }
    if (maxStack > 0 && slot.Changeable.CurrentStack + amount > maxStack) {
        amount = maxStack - slot.Changeable.CurrentStack;
    }
    slot.Changeable.CurrentStack += amount;
    refreshInventory(Ctx.Context);
    log(L"wishShelf: refilled matched slot " + std::to_wstring(index) +
        L" (+" + std::to_wstring(amount) +
        L" -> " + std::to_wstring(slot.Changeable.CurrentStack) + L")");
}

static void noopHook(UnrealScriptFunctionCallableContext&, void*) {}

// Vanilla's suit branch ignores transmog hiding. Nulling Gear_SuitBP during the visual
// functions makes the game take its own no-suit path.

static bool setObjectProperty(UObject* obj, const wchar_t* name, UObject* value) {
    if (!obj) {
        return false;
    }
    FProperty* prop = obj->GetPropertyByNameInChain(name);
    auto* objProp = CastField<FObjectPropertyBase>(prop);
    if (!objProp) {
        return false;
    }
    objProp->SetObjectPropertyValue(prop->ContainerPtrToValuePtr<void>(obj), value);
    return true;
}

static bool getBoolArrayElement(UObject* obj, const wchar_t* name, int32_t index, bool fallback) {
    if (!obj) {
        return fallback;
    }
    FProperty* prop = obj->GetPropertyByNameInChain(name);
    if (!CastField<FArrayProperty>(prop)) {
        return fallback;
    }
    const auto* arr = reinterpret_cast<const TArray<bool>*>(prop->ContainerPtrToValuePtr<void>(obj));
    if (index < 0 || index >= arr->Num()) {
        return fallback;
    }
    return (*arr)[index];
}

static int32_t getByteParam(UnrealScriptFunctionCallableContext& Ctx, const wchar_t* name) {
    UFunction* fn = Ctx.TheStack.Node();
    if (!fn) {
        return -1;
    }
    for (FProperty* prop : TFieldRange<FProperty>(fn, EFieldIterationFlags::IncludeDeprecated)) {
        if (prop->GetName() == name) {
            return *prop->ContainerPtrToValuePtr<uint8_t>(Ctx.TheStack.Locals());
        }
    }
    return -1;
}

template <typename Fill>
static void callWithParams(UObject* obj, const wchar_t* fnName, Fill fill) {
    UFunction* fn = obj ? obj->GetFunctionByNameInChain(fnName) : nullptr;
    if (!fn) {
        return;
    }
    std::vector<uint8_t> params(fn->GetStructureSize());
    for (FProperty* prop : TFieldRange<FProperty>(fn, EFieldIterationFlags::IncludeDeprecated)) {
        fill(prop->GetName(), params.data() + prop->GetOffset_ForInternal(), prop);
    }
    obj->ProcessEvent(fn, params.data());
}

static bool isSuitHiddenByTransmog(UObject* player) {
    UObject* tmog = getObjectProperty(player, STR("TmogInventory"));
    if (!tmog) {
        return false;
    }
    const bool transmogOn = getBoolArrayElement(tmog, STR("DisableTransmogArray"), kSuitTransmogIndex, true);
    const bool visible = getBoolArrayElement(tmog, STR("TransmogVisibility"), kSuitTransmogIndex, true);
    return transmogOn && !visible;
}

struct SuitStash {
    UObject* player;
    UObject* suit;
    bool isSuitSlot;
};
static std::vector<SuitStash> g_suitStash;

struct SuitApplied {
    FWeakObjectPtr player;
    bool hidden;
};
static std::vector<SuitApplied> g_suitApplied;

static bool* findSuitApplied(UObject* player) {
    for (auto& entry : g_suitApplied) {
        if (entry.player.Get() == player) {
            return &entry.hidden;
        }
    }
    return nullptr;
}

static void setSuitApplied(UObject* player, bool hidden) {
    if (bool* existing = findSuitApplied(player)) {
        *existing = hidden;
        return;
    }
    std::erase_if(g_suitApplied, [](const SuitApplied& e) { return !e.player.Get(); });
    g_suitApplied.push_back({FWeakObjectPtr(player), hidden});
}

static void beginSuitVisual(UObject* player, bool isSuitSlot) {
    SuitStash frame{player, nullptr, isSuitSlot};
    UObject* suit = g_config.transmogHideSuitAndBackpack ? getObjectProperty(player, STR("Gear_SuitBP")) : nullptr;
    if (suit) {
        const bool hidden = isSuitHiddenByTransmog(player);
        if (isSuitSlot) {
            setSuitApplied(player, hidden);
        }
        if (hidden) {
            if (isSuitSlot) {
                // The skipped suit branch would attach and hide the logic actor.
                callWithParams(player, STR("Attach Logic Actor and Hide It"),
                               [&](const std::wstring& name, void* at, FProperty* prop) {
                                   if (name == L"LogicActor") {
                                       if (auto* objProp = CastField<FObjectPropertyBase>(prop)) {
                                           objProp->SetObjectPropertyValue(at, suit);
                                       }
                                   }
                               });
                log(L"suit: hidden by transmog");
            }
            setObjectProperty(player, STR("Gear_SuitBP"), nullptr);
            frame.suit = suit;
        }
    }
    g_suitStash.push_back(frame);
}

static SuitStash endSuitVisual() {
    if (g_suitStash.empty()) {
        return {};
    }
    SuitStash frame = g_suitStash.back();
    g_suitStash.pop_back();
    if (frame.suit && !getObjectProperty(frame.player, STR("Gear_SuitBP"))) {
        setObjectProperty(frame.player, STR("Gear_SuitBP"), frame.suit);
    }
    return frame;
}

static void pre_UpdateGearVisualStatus(UnrealScriptFunctionCallableContext& Ctx, void*) {
    beginSuitVisual(Ctx.Context, getByteParam(Ctx, L"EquipSlot") == kSuitSlot);
}

static void post_UpdateGearVisualStatus(UnrealScriptFunctionCallableContext& Ctx, void*) {
    const SuitStash frame = endSuitVisual();
    UObject* player = Ctx.Context;
    if (!g_config.transmogHideSuitAndBackpack || !player || !g_suitStash.empty() || frame.isSuitSlot) {
        return;
    }
    if (!getObjectProperty(player, STR("Gear_SuitBP"))) {
        return;
    }
    const bool hidden = isSuitHiddenByTransmog(player);
    const bool* applied = findSuitApplied(player);
    if ((applied ? *applied : false) == hidden) {
        return;
    }
    callWithParams(player, STR("Update Gear Visual Status"),
                   [](const std::wstring& name, void* at, FProperty*) {
                       if (name == L"EquipSlot") {
                           *static_cast<uint8_t*>(at) = kSuitSlot;
                       }
                   });
}

static void pre_UpdateFPMeshVisibility(UnrealScriptFunctionCallableContext& Ctx, void*) {
    beginSuitVisual(Ctx.Context, false);
}

static void post_UpdateFPMeshVisibility(UnrealScriptFunctionCallableContext&, void*) {
    endSuitVisual();
}

// StartAttachTrinket uses the backpack socket only while Gear_BackpackBP is valid, so
// nulling it during the call selects the body attachment.
static bool isBackpackHiddenByTransmog(UObject* player) {
    UObject* tmog = getObjectProperty(player, STR("TmogInventory"));
    if (!tmog) {
        return false;
    }
    const bool transmogOn = getBoolArrayElement(tmog, STR("DisableTransmogArray"), kBackpackTransmogIndex, true);
    const bool visible = getBoolArrayElement(tmog, STR("TransmogVisibility"), kBackpackTransmogIndex, true);
    return transmogOn && !visible;
}

struct BackpackStash {
    UObject* player;
    UObject* backpack;
};
static std::vector<BackpackStash> g_backpackStash;

static void pre_StartAttachTrinket(UnrealScriptFunctionCallableContext& Ctx, void*) {
    BackpackStash frame{getObjectParam(Ctx, L"AttachedCharacter"), nullptr};
    if (g_config.transmogHideSuitAndBackpack && frame.player) {
        UObject* backpack = getObjectProperty(frame.player, STR("Gear_BackpackBP"));
        if (backpack && isBackpackHiddenByTransmog(frame.player)) {
            setObjectProperty(frame.player, STR("Gear_BackpackBP"), nullptr);
            frame.backpack = backpack;
            log(L"trinket: attaching to body, backpack hidden by transmog");
        }
    }
    g_backpackStash.push_back(frame);
}

static void post_StartAttachTrinket(UnrealScriptFunctionCallableContext&, void*) {
    if (g_backpackStash.empty()) {
        return;
    }
    BackpackStash frame = g_backpackStash.back();
    g_backpackStash.pop_back();
    if (frame.backpack && !getObjectProperty(frame.player, STR("Gear_BackpackBP"))) {
        setObjectProperty(frame.player, STR("Gear_BackpackBP"), frame.backpack);
    }
}

static void pre_TransmogSlotEmptyClicked(UnrealScriptFunctionCallableContext& Ctx, void*) {
    UObject* slot = Ctx.Context;
    if (!g_config.transmogHideSuitAndBackpack || !slot) {
        return;
    }
    auto* slotType = static_cast<uint8_t*>(slot->GetValuePtrByPropertyNameInChain(STR("SlotType")));
    if (!slotType || (*slotType != kSuitSlot && *slotType != kBackpackSlot)) {
        return;
    }
    if (auto* allow = CastField<FBoolProperty>(slot->GetPropertyByNameInChain(STR("AllowClickEmptyToHide")))) {
        allow->SetPropertyValueInContainer(slot, true);
    }
}

bool tryInit(const TweakConfig& config) {
    g_config = config;
    if (g_playerClass) {
        applyTweaksToObject(g_playerClass->GetClassDefaultObject());
        return true;
    }

    FSoftObjectPath(FString(kPlayerClassPath)).TryLoad();
    g_playerClass = UObjectGlobals::StaticFindObject<UClass*>(nullptr, nullptr, kPlayerClassPath);
    if (!g_playerClass) {
        return false;
    }

    applyTweaksToObject(g_playerClass->GetClassDefaultObject());
    registerHooks();
    log(L"Player class resolved; tweaks applied to defaults, hooks registered");
    return true;
}

static bool registerHook(const wchar_t* fullName,
                         UnrealScriptFunctionCallable pre,
                         UnrealScriptFunctionCallable post) {
    try {
        if (!pre) {
            pre = noopHook;
        }
        if (!post) {
            post = noopHook;
        }
        UObjectGlobals::RegisterHook(fullName, pre, post, nullptr);
        return true;
    } catch (const std::exception& e) {
        const char* what = e.what();
        std::wstring msg(what, what + std::strlen(what));
        RC::Output::send<RC::LogLevel::Error>(STR("[RandomTweaks] Hook FAILED: {} — {}\n"), fullName, msg.c_str());
        return false;
    }
}

int registerHooks() {
    int count = 0;
    count += registerHook(kProcessDamagePath, pre_ProcessDamage, nullptr);
    count += registerHook(kBeginPlayPath, pre_ReceiveBeginPlay, nullptr);
    count += registerHook(
        STR("/Game/Blueprints/Characters/Abiotic_PlayerCharacter.Abiotic_PlayerCharacter_C:LocalUpdateWalkSpeed"),
        nullptr, post_LocalUpdateWalkSpeed);
    count += registerHook(
        STR("/Game/Blueprints/Characters/Abiotic_PlayerCharacter.Abiotic_PlayerCharacter_C:LocalUpdateJumpHeight"),
        nullptr, post_LocalUpdateJumpHeight);
    count += registerHook(kIsInventorySlotEmptyPath, nullptr, post_IsInventorySlotEmpty);
    count += registerHook(kUpdateGearVisualPath, pre_UpdateGearVisualStatus, post_UpdateGearVisualStatus);
    count += registerHook(kUpdateFPMeshVisibilityPath, pre_UpdateFPMeshVisibility, post_UpdateFPMeshVisibility);
    FSoftObjectPath(FString(kTrinketClassPath)).TryLoad();
    count += registerHook(kStartAttachTrinketPath, pre_StartAttachTrinket, post_StartAttachTrinket);
    FSoftObjectPath(FString(kTransmogSlotClassPath)).TryLoad();
    count += registerHook(kTransmogSlotEmptyClickPath, pre_TransmogSlotEmptyClicked, nullptr);
    return count;
}
