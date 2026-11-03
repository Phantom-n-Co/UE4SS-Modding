#pragma once
#include <Unreal/UObject.hpp>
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
using RC::Unreal::int32;
using RC::Unreal::uint8;

// Mirrors of the game's native structs, checked against reflection by initGameLayout().

namespace ELiquidType {
    enum Type : uint8 { Empty = 0, Water = 1, Battery = 7, Laser = 12 };
}
namespace EInventorySlotType {
    enum Type : uint8 { EquipmentSlot_Hacker = 12, EquipmentSlot_Companion = 15 };
}

class UAbiotic_InventoryComponent_C;
class AAbiotic_PlayerCharacter_C;

// Polymorphic: +0x00 is a vtable pointer, not a UDataTable*.
struct FRowHandle {
    void* VTable;
    FName RowName;
};

struct FAnyItemRowHandle {
    FRowHandle Handle;
    uint8 Table;
};

struct FAbioticInventoryChangeableData {
    FString AssetID;
    double CurrentItemDurability;
    double MaxItemDurability;
    int32 CurrentStack;
    int32 CurrentAmmoInMagazine;
    int32 LiquidLevel;
    ELiquidType::Type CurrentLiquid;
    FRowHandle TextureVariantRow;
    bool DynamicState;
    FString PlayerMadeString;
    char GameplayTags[0x20];
    TArray<uint8> DynamicProperties;
};

struct FAbioticInventoryItemSlot {
    FRowHandle ItemDataTable;
    FAbioticInventoryChangeableData ChangeableData;
};

#pragma pack(push, 4)
struct FInventorySlotSelected_Struct {
    UAbiotic_InventoryComponent_C* Inventory;
    int32 Index;
};
#pragma pack(pop)

struct FSortedItem {
    FName RowName;
    int32 SourceIndex;
    char pad_0C[0x4];
    char ItemName[0x10]; // FText
    int32 StackCount;
    int32 MaxStackCount;
    float TotalWeight;
    uint8 ItemType;
};

struct FAbioticItemInput {
    FAnyItemRowHandle Item;
    int32 Count;
};

// Native detour params: the value array is inline, out/ref params are pointers.
struct FSortInventoryArray_Params {
    TArray<FSortedItem> InventoryArray;
    TArray<int32>* OutIndexesToClear;
};

static_assert(sizeof(FRowHandle) == 0x10, "FRowHandle size");
static_assert(sizeof(FAnyItemRowHandle) == 0x18, "FAnyItemRowHandle size");
static_assert(sizeof(FAbioticInventoryChangeableData) == 0x88, "changeable data size");
static_assert(sizeof(FAbioticInventoryItemSlot) == 0x98, "slot size");
static_assert(sizeof(FInventorySlotSelected_Struct) == 0xC, "selected struct size");
static_assert(sizeof(FSortedItem) == 0x30, "FSortedItem size");
static_assert(sizeof(FAbioticItemInput) == 0x20, "FAbioticItemInput size");
