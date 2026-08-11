#pragma once
#include <Unreal/UObject.hpp>
#include <Unreal/UObjectGlobals.hpp>
#include <Unreal/UFunctionStructs.hpp>
#include <Unreal/Engine/UDataTable.hpp>
#include <Unreal/FString.hpp>
#include <Unreal/NameTypes.hpp>
#include <Unreal/Core/Containers/Array.hpp>
#include <cstddef>

using RC::Unreal::UObject;
using RC::Unreal::UDataTable;
using RC::Unreal::FName;
using RC::Unreal::FString;
using RC::Unreal::TArray;
using RC::Unreal::TEnumAsByte;
using RC::Unreal::int32;
using RC::Unreal::uint8;

namespace E_LiquidType {
    enum Type { None = 0, Water = 1, Energy = 7, LaserEnergy = 12 };
}
namespace E_InventorySlotType {
    enum Type {
        Hotbar = 0,
        InventoryBackpack = 1,
        EquipmentSlotsAll = 2,
        EquipmentSlotTorso = 3,
        EquipmentSlotHead = 4,
        EquipmentSlotLegs = 5,
        EquipmentSlotBackpack = 6,
        EquipmentSlotArms = 7,
        EquipmentSlotSuit = 8,
        EquipmentSlotHeadlamp = 9,
        EquipmentSlotTrinket = 10,
        EquipmentSlotWristwatch = 11,
        EquipmentSlotHacker = 12,
        EquipmentSlotShield = 13,
        EquipmentSlotTrinket2 = 14,
        EquipmentSlotCompanion = 15,
        Max = 16,
    };
}

class UAbiotic_InventoryComponent_C;
class AAbiotic_PlayerCharacter_C;
class ADeployed_LiquidContainer_ParentBP_C;
class AAbioticDeployed_CraftingBench_ParentBP_C;

struct FDataTableRowHandle {
    UDataTable* DataTable;
    FName RowName;
};

struct FAbiotic_InventoryChangeableDataStruct {
    char AssetID_25[0x10];
    double CurrentItemDurability_4;
    double MaxItemDurability_6;
    int32 CurrentStack_9;
    int32 CurrentAmmoInMagazine_12;
    int32 LiquidLevel_46;
    TEnumAsByte<E_LiquidType::Type> CurrentLiquid_19;
    FDataTableRowHandle TextureVariantRow_28;
    bool DynamicState_39;
    FString PlayerMadeString_42;
    char GameplayTags_45[0x20];
    TArray<uint8> DynamicProperties_50;
};

struct FAbiotic_InventoryItemSlotStruct {
    FDataTableRowHandle ItemDataTable_18;
    FAbiotic_InventoryChangeableDataStruct ChangeableData_12;
};

struct FInventorySlotSelected_Struct {
#pragma pack(push, 4)
    UAbiotic_InventoryComponent_C* Inventory_2;
    int32 Index_5;
#pragma pack(pop)
};

struct FSAItemRow {
    char pad0[0x238];
    int32 StackSize_47;
    char pad1[0x3F0 - 0x23C];
    struct { TEnumAsByte<E_InventorySlotType::Type> EquipSlot_5; } EquipmentData_100;
};

struct FSortedItem {
    FName RowName;
    int32 SourceIndex;
    char pad_0C[0x4];
    char ItemName[0x10];
    int32 StackCount;
    int32 MaxStackCount;
    float TotalWeight;
    uint8 ItemType;
};

struct SInventoryView {
    char pad0[0x00B0];
    TArray<FAbiotic_InventoryItemSlotStruct> CurrentInventory;
};

struct SActorPlayerView {
    char pad0[0x0A00];
    UAbiotic_InventoryComponent_C* CharacterInventory;
    char pad1[0x1730 - 0x0A08];
    UAbiotic_InventoryComponent_C* CharacterEquipSlotInventory;
    UAbiotic_InventoryComponent_C* CharacterHotbarInventory;
    char pad2[0x1B08 - 0x1740];
    FInventorySlotSelected_Struct Server_LastSelectedHotbarItem;
};

struct SDeployedContainerView {
    char pad0[0x0888];
    int32 Liquid_FillLevel;
    int32 Liquid_MaxFill;
    char pad1[0x0930 - 0x0890];
    bool InfiniteSource;
};

#pragma pack(push, 4)
struct FServer_TryChangeValueInLiquidContainer_Params {
    UAbiotic_InventoryComponent_C* Inventory;
    int32 SlotIndex;
    int32 NewLiquidValue;
    TEnumAsByte<E_LiquidType::Type> LiquidType;
    FName OptionalItemRow;
    bool Success;
};
#pragma pack(pop)

struct FTryFill_TO_PlayerContainer_Params {
    AAbiotic_PlayerCharacter_C* PlayerCharacter;
    bool OnlyCheck;
    bool Success;
    void* WarningMessage;
};

struct FTryFill_FROM_PlayerContainer_Params {
    AAbiotic_PlayerCharacter_C* PlayerCharacter;
    bool ChangeExistingLiquidType;
    TEnumAsByte<E_LiquidType::Type> NewLiquidType;
    bool OnlyCheck;
    bool Success;
};

struct FServer_ModifyFillState_Params {
    TEnumAsByte<E_LiquidType::Type> Liquid;
    int32 NewLiquidValue;
    bool SkipSave;
    AAbiotic_PlayerCharacter_C* FillInstigator;
};

// Native detour params: the value array is inline, out/ref params are pointers.
struct FSortInventoryArray_Params {
    TArray<FSortedItem> InventoryArray;
    TArray<int32>* OutIndexesToClear;
};

struct FGetNewMaxStackSize_Params {
    int32 CurrentMaxStackSize;
    UObject* __WorldContext;
};

struct FIsInventoryFull_Params {
    bool IgnoreStackSize;
};

struct FAbioticItemCount_Struct {
    FDataTableRowHandle Item;
    int32 Count;
    char pad_14[0x4];
};

using FNativeItemCountView = FAbioticItemCount_Struct;

struct FAreItemsAvailable_Params {
    TArray<FAbioticItemCount_Struct> Items;
    AAbiotic_PlayerCharacter_C* Player;
};

struct FServer_TryCraftUpgrade_Params {
    AAbiotic_PlayerCharacter_C* Player;
};

struct FGetItemInSlot_Params {
    UAbiotic_InventoryComponent_C* Inventory;
    int32 Index;
};

struct SCraftingBenchView {
    char pad0[0x0878];
    UAbiotic_InventoryComponent_C* UpgradeInventory;
};

struct FTryPlaceIteminInventorySlot_Params {
    FDataTableRowHandle DataTableRowHandle;
    FAbiotic_InventoryChangeableDataStruct ChangeableData;
    int32 TargetIndex;
    bool CheckOnly;
    bool IsEquippingGear_;
    int32* Remaining;
    bool* Success;
    FAbiotic_InventoryItemSlotStruct* CurrentItem;
};

static_assert(sizeof(FDataTableRowHandle) == 0x10, "FDataTableRowHandle layout");
static_assert(sizeof(FAbioticItemCount_Struct) == 0x18, "Abiotic item count layout");
static_assert(sizeof(FNativeItemCountView) == 0x18, "Native item count layout");
static_assert(sizeof(FAbiotic_InventoryChangeableDataStruct) == 0x88, "changeable data size");
static_assert(sizeof(FAbiotic_InventoryItemSlotStruct) == 0x98, "slot size");
static_assert(sizeof(FInventorySlotSelected_Struct) == 0xC, "selected struct size");
static_assert(sizeof(FSortedItem) == 0x30, "FSortedItem size");
static_assert(offsetof(FAbiotic_InventoryChangeableDataStruct, CurrentStack_9) == 0x20, "CurrentStack offset");
static_assert(offsetof(FAbiotic_InventoryChangeableDataStruct, LiquidLevel_46) == 0x28, "LiquidLevel offset");
static_assert(offsetof(FAbiotic_InventoryChangeableDataStruct, TextureVariantRow_28) == 0x30, "TextureVariant offset");
static_assert(offsetof(FSAItemRow, StackSize_47) == 0x238, "StackSize offset");
static_assert(offsetof(FSAItemRow, EquipmentData_100) == 0x3F0, "EquipmentData offset");
static_assert(offsetof(SInventoryView, CurrentInventory) == 0xB0, "CurrentInventory offset");
static_assert(offsetof(SDeployedContainerView, Liquid_FillLevel) == 0x888, "Liquid_FillLevel offset");
static_assert(offsetof(SDeployedContainerView, InfiniteSource) == 0x930, "InfiniteSource offset");
static_assert(offsetof(SActorPlayerView, CharacterHotbarInventory) == 0x1738, "CharacterHotbar offset");
static_assert(offsetof(SActorPlayerView, Server_LastSelectedHotbarItem) == 0x1B08, "Server_LastSelected offset");
