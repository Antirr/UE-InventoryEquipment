# Inventory & Equipment System (UE5 C++)

A replicated, spatial grid inventory and equipment system for Unreal Engine 5.7, built as a self-contained plugin (`Plugins/Inventory`) on **CommonUI**, **MVVM** and the **Gameplay Ability System**.

> **Built on top of a course.** This project started from Stephen Ulibarri's (Druid Mechanics) course
> *Unreal Engine 5 C++ Inventory Systems* ([Udemy](https://www.udemy.com/course/unreal-engine-5-inventory-systems/) · [course source](https://github.com/DruidMech/InventorySystems)).
> The course covers the core grid inventory, item manifests and fragments, pickups and equipping.
> Everything listed under **Extensions** below is my own work on top of it.

> **Work in progress.** The move to CommonUI and MVVM is still ongoing.

## Extensions beyond the course

- **CommonUI + MVVM UI (in progress).** Moving the UI from plain UMG onto CommonUI, with a primary game layout and UI manager subsystem, and moving widget state into FieldNotify viewmodels (`ViewModels/`): inventory, grid slots, equip slots, hotbar, item pop-ups, interaction and selection.
- **GameplayTag categories.** Replaced the hardcoded enum item categories and per-category grid widgets with GameplayTag-driven containers and a single reusable grid widget.
- **Fragment viewmodels.** Item fragments expose their own viewmodels, so the item tooltip/pop-up is composed from whatever fragments an item has, with no per-item widget code.
- **GAS integration.** Equipment grants abilities and attribute modifiers through a GAS equipment handler. An effect mediator compacts all modifiers per category into a single gameplay effect (weapons, armour, set bonuses, item passives), so cost stays flat as more items and systems add to it.
- **Set bonuses.** Data-defined equipment sets with threshold bonuses.
- **Weapon actor pooling.** Static and skeletal mesh weapon actors are pooled, so equipping doesn't spawn a new actor each time.
- **Hotbar.** Hotbar component, cycleable and responsive hotbar widgets.
- **Dynamic fragments.** Runtime item state (timers and similar) with a shared tick manager in place of per-item ticking.
- **Multiplayer selection.** Selection viewmodel aware of other players' selections in shared containers.

## Project layout

```
Plugins/Inventory/
├── Source/Inventory/
│   ├── Public/ & Private/
│   │   ├── InventoryManagement/   inventory component, fast-array replication
│   │   ├── Items/                 manifests, fragments, world pickups
│   │   ├── EquipmentManagement/   equipment component, equip actors, GAS handler
│   │   ├── Effects/               effect mediator (one GE per category)
│   │   ├── SetBonus/              set definitions
│   │   ├── HotbarManagement/      hotbar components
│   │   ├── ViewModels/            MVVM viewmodels
│   │   ├── UI/                    CommonUI layout + UI manager subsystem
│   │   └── Widgets/               views
└── Content/                       widget and data assets
Source/InventoryCourse/            sample game module (character, player state, attribute set)
```

## Building

Unreal Engine 5.7. Open `InventoryCourse.uproject` and let it build, or generate project files and build from your IDE.

The art used in the project (course assets and marketplace packs) can't be redistributed, so `/Content` is not included. The code compiles and the plugin loads, but meshes, textures and the demo level are missing.
