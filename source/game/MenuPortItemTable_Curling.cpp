// game/MenuPortItemTable_Curling.cpp -- OWNER: UI package.  Screens new in DQ6 (MenuPortItemTable.cs): CurlingRoot/Select/Score (slime curling minigame menus) and BattleSlime_Complete/List/Select
// (slime battle ranking menus) + Sub_BattleSlimeButton.  First pass by tools/menu_cs2cpp.py.
#include "game/MenuPortItemTable.hpp"
#include "utils/logger.h"

static const float kBattleSlimeLineSpacing = 2.47f;       // C# BATTLE_SLIME_LINE_SPACING

MenuPortItem* MenuPortItemTable::Make_CurlingRoot(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(420, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 256.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(6, 0, menuPortItem->AddParts(menuParts), 1);
	Sub_ShopButton(menuPortItem, menuParts, 9.5f, 0, 0.f, 180.5f, 390.f);
	Sub_ShopButton(menuPortItem, menuParts, 9.5f, 1, -108.025f, 110.5f, 174.5f);
	Sub_ShopButton(menuPortItem, menuParts, 9.5f, 2, 108.025f, 110.5f, 174.5f);
	Sub_ShopAbort(menuPortItem, menuParts, 9.5f);
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_CurlingSelect(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(421, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 263.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 58.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.25f);
	menuParts->AddTextMesh(Vector3(198.f, 4.f, 58.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.25f);
	menuParts->AddTextMesh(Vector3(225.f, 4.f, 428.f), 9.f, TextAlignment::Center, TextAnchor::MiddleCenter);
	menuParts->AddTextMesh(Vector3(65.f, 4.f, 396.5f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.6f);
	menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(6, 0, menuPortItem->AddParts(menuParts), 1);
	menuPortItem->SetTableForItemParam(6, 1, menuPortItem->AddParts(menuParts), 2);
	menuPortItem->SetTableForItemParam(6, 2, menuPortItem->AddParts(menuParts), 3);
	menuPortItem->SetTableForItemParam(10, 0, menuPortItem->AddParts(menuParts), 4);
	menuPortItem->SetTableForItemParam(10, 1, menuPortItem->AddParts(menuParts), 5);
	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 2; j++)
		{
			Sub_StatusButton(menuPortItem, (short)(j + i * 2), 178.56001f, 10.8f, 108.75f * (float)((j << 1) - 1), 4.f, 209.f - (float)(54 * i), menuParts->transform());
		}
	}
	menuPortItem->SetTableForCode(5, 11);
	Sub_BackButton(menuPortItem)->transform()->SetParent(menuParts->transform());
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_CurlingScore(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(422 + type, 6, 0.f, 0.f, -2.f);
	if (type == 0)
	{
		menuParts->AddTextMesh(Vector3(11.5f, 4.f, 294.5f), 9.f);
		menuParts->AddTextMesh(Vector3(18.f, 4.f, 249.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.9f);
		menuParts->AddTextMesh(Vector3(318.f, 4.f, 249.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.9f);
	}
	else
	{
		menuParts->AddTextMesh(Vector3(11.5f, 4.f, 327.5f), 9.f);
		menuParts->AddTextMesh(Vector3(18.f, 4.f, 283.5f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.9f);
		menuParts->AddTextMesh(Vector3(318.f, 4.f, 283.5f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.9f);
	}
	short partsNo = menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(6, 0, partsNo, 1);
	menuPortItem->SetTableForItemParam(0, 0, partsNo, 2);
	menuPortItem->SetTableForItemParam(0, 1, partsNo, 3);
	Sub_BackButton(menuPortItem)->transform()->SetParent(menuParts->transform());
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_BattleSlime_Complete(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(544, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(18.f, 4.f, 440.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, kBattleSlimeLineSpacing);
	menuParts->AddTextMesh(Vector3(390.f, 4.f, 440.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, kBattleSlimeLineSpacing);
	short partsNo = menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(0, 0, partsNo, 1);
	menuPortItem->SetTableForItemParam(0, 1, partsNo, 2);
	Sub_BackButton(menuPortItem)->transform()->SetParent(menuParts->transform());
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_BattleSlime_List(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(545, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 492.f), 9.f);
	menuParts->AddTextMesh(Vector3(18.f, 4.f, 440.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, kBattleSlimeLineSpacing);
	menuParts->AddTextMesh(Vector3(254.f, 4.f, 440.f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, kBattleSlimeLineSpacing);
	short partsNo = menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(0, 0, partsNo, 1);
	menuPortItem->SetTableForItemParam(1, 0, partsNo, 2);
	menuPortItem->SetTableForItemParam(1, 1, partsNo, 3);
	Sub_BackButton(menuPortItem)->transform()->SetParent(menuParts->transform());
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_BattleSlime_Select(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(546, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 426.f), 9.f);
	menuParts->AddTextMesh(Vector3(434.5f, 4.f, 426.f), 9.f, TextAlignment::Left, TextAnchor::UpperRight);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 530.f), 9.f);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 498.f), 9.f);
	menuParts->AddTextMesh(Vector3(248.5f, 4.f, 498.f), 9.f);
	GameObject* gameObject = menuParts->AddTextMesh(7, 0.f, 4.f, 99.f, 9.5f, TextAlignment::Center, TextAnchor::MiddleCenter);
	MenuParts* menuParts2 = MenuParts::CreateButtonIcon(10, 0, 1.f, -1, 4);
	menuParts2->Build(4, 7, -180.f, 4.f, 99.f, gameObject->transform);
	menuPortItem->AddParts(menuParts2);
	menuParts2 = MenuParts::CreateButtonIcon(10, 1, 1.f, -1, 8);
	menuParts2->Build(4, 7, 180.f, 4.f, 99.f, gameObject->transform);
	menuPortItem->AddParts(menuParts2);
	short partsNo = menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(9, 0, partsNo, 1);
	menuPortItem->SetTableForItemParam(9, 1, partsNo, 2);
	menuPortItem->SetTableForItemParam(9, 2, partsNo, 3);
	menuPortItem->SetTableForItemParam(10, 0, partsNo, 4);
	menuPortItem->SetTableForItemParam(10, 1, partsNo, 5);
	menuPortItem->SetTableForItemParam(11, 0, partsNo, 6);
	for (int i = 0; i < 4; i++)
	{
		Sub_BattleSlimeButton(menuPortItem, (short)i, 347 - 62 * i, menuParts->transform());
	}
	Sub_BackButton(menuPortItem)->transform()->SetParent(menuParts->transform());
	return menuPortItem;
}

short MenuPortItemTable::Sub_BattleSlimeButton(MenuPortItem* item, short bid, float z, Transform* parent) {
	MenuParts* menuParts = MenuParts::CreateButton(390.f, 18.f, bid, 16);
	menuParts->Build(4, 7, 0.f, 4.f, z, parent);
	menuParts->AddTextMesh(Vector3(-200.f, 8.f, 0.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	menuParts->AddTextMesh(Vector3(45.f, 8.f, 0.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	menuParts->AddTextMesh(Vector3(200.f, 8.f, 0.f), 9.f, TextAlignment::Left, TextAnchor::MiddleRight);
	short num = item->AddParts(menuParts);
	item->SetTableForItemParam(bid, 0, num, 1);
	item->SetTableForItemParam(bid, 1, num, 2);
	item->SetTableForItemParam(bid, 2, num, 3);
	return num;
}

