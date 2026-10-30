// game/MenuPortItemTable_Town.cpp -- OWNER: UI package.  Screens new in DQ6 (MenuPortItemTable.cs): ChangeName_Root/Select, MenuSelectA/B, Status_Detail, TargetCharaList2, ShopPicture,
// DamaRoot/DamaList, BlackSmithItemList, ContestRoot + their Sub_ helpers.  First pass by tools/menu_cs2cpp.py, then fixed by hand (shared closure variables -> shared_ptr, 2-D arrays).
#include "game/MenuPortItemTable.hpp"
#include <cfloat>
#include "utils/logger.h"

namespace {
struct DamaTextHint {
  Vector3 pos; TextAnchor anchor; float lineSpacing;
  DamaTextHint(float _x, float _y, float _z, TextAnchor _anchor, float _lineSpacing) : pos(_x, _y, _z), anchor(_anchor), lineSpacing(_lineSpacing) {}
};
struct BlackSmith_TextHint {
  float xpos, xpos2, tsize; TextAnchor textA;
  BlackSmith_TextHint(float _xpos, float _xpos2, float _tsize, TextAnchor _textA) : xpos(_xpos), xpos2(_xpos2), tsize(_tsize), textA(_textA) {}
};
}  // namespace

MenuPortItem* MenuPortItemTable::Make_ChangeName_Root(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(243, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 186.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	menuPortItem->SetTableForItemParam(6, 0, menuPortItem->AddParts(menuParts), 1);
	Sub_ShopButton(menuPortItem, menuParts, 8.5f, 0, -95.700005f, 110.5f);
	Sub_ShopButton(menuPortItem, menuParts, 8.5f, 1, 95.700005f, 110.5f);
	MenuParts* menuParts2 = MenuParts::CreateButton(100.f, 24.f, 5, 32);
	menuParts2->Build(4, 7, 152.5f, 4.f, 33.5f, menuParts->transform());
	menuParts2->AddTextMesh(Vector3(0.f, 4.f, 0.f), 8.5f, TextAlignment::Center, TextAnchor::MiddleCenter);
	menuPortItem->SetTableForItemParam(5, 0, menuPortItem->AddParts(menuParts2), 1);
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_ChangeName_Select(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(378, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(225.f, 4.f, 317.f), 9.5f, TextAlignment::Center, TextAnchor::MiddleCenter);
	short num = menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(6, 0, num, 1);
	Sub_ChangeNameButton(menuPortItem, menuParts, 0, -106.f, 238.f);
	Sub_ChangeNameButton(menuPortItem, menuParts, 1, 106.f, 238.f);
	Sub_ChangeNameButton(menuPortItem, menuParts, 2, -106.f, 158.f);
	Sub_ChangeNameButton(menuPortItem, menuParts, 3, 106.f, 158.f);
	Sub_ShopPageing(menuPortItem, menuParts, num, 6, 1, 6);
	Sub_BackButton(menuPortItem)->transform()->SetParent(menuParts->transform());
	return menuPortItem;
}

void MenuPortItemTable::Sub_ChangeNameButton(MenuPortItem* item, MenuParts* parent, short no, float x, float y) {
	MenuParts* p = MenuParts::CreateButton(160.f, 27.f, no, 16);
	p->ChangeParts(1);
	p->AddIcon(0, 8.f, 2.f, -4.f, 0, false);
	p->Build(4, 7, x, 4.f, y, parent->transform());
	if (GetLangages::m_langagesNumber != 0)
	{
		MenuParts::APPLY_HERO = 1;
	}
	p->AddTextMesh(Vector3(20.f, 4.f, 12.f), 9.5f, TextAlignment::Center, TextAnchor::UpperCenter);
	p->AddTextMesh(Vector3(-90.f, 4.f, 24.f), 9.5f);
	p->AddTextMesh(Vector3(-88.f, 4.f, -34.f), 9.5f);
	short partsNo = item->AddParts(p);
	item->SetTableForCode(no, partsNo);
	item->SetTableForItemParam(no, 1, partsNo, 1);
	item->SetTableForItemParam(no, 2, partsNo, 2);
	item->SetTableForItemParam(no, 3, partsNo, 3);
	p->m_list[3]->m_intChanger = [p](int value)
	{
		p->m_list[3]->m_stringChanger((0 >= value) ? std::string() : std::to_string(value));
	};
}

MenuPortItem* MenuPortItemTable::Make_MenuSelectA(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(384, 6, 0.f, 0.f, -2.f);
	Transform* transform = menuParts->AddTextMesh(Vector3(11.5f, 4.f, 283.f), 9.5f, TextAlignment::Center, TextAnchor::MiddleLeft)->transform;
	menuPortItem->SetTableForItemParam(3, 0, menuPortItem->AddParts(menuParts), 1);
	for (short num = 0; num < 3; num++)
	{
		Sub_MenuSelectButtonA(menuPortItem, menuParts->transform(), num, 226.f - (float)(num * 61));
	}
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_MenuSelectB(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(385, 6, 0.f, 0.f, -2.f);
	menuParts->AddTextMesh(Vector3(11.5f, 4.f, 228.5f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	menuPortItem->SetTableForItemParam(4, 0, menuPortItem->AddParts(menuParts), 1);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 0, -107.200005f, 169.75f);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 1, 107.200005f, 169.75f);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 2, -107.200005f, 105.25f);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 3, 107.200005f, 105.25f);
	menuPortItem->SetTableForCode(0, 4);
	return menuPortItem;
}

void MenuPortItemTable::Sub_MenuSelectButtonA(MenuPortItem* item, Transform* parent, short i, float y) {
	MenuParts* menuParts = MenuParts::CreateButton(390.f, 18.f, i, 16);
	menuParts->Build(4, 7, 0.f, 4.f, y, parent);
	menuParts->AddTextMesh(Vector3(0.f, 4.f, 0.5f), 9.f, TextAlignment::Left, TextAnchor::MiddleCenter);
	item->SetTableForItemParam(i, 0, item->AddParts(menuParts), 1);
}

Transform* MenuPortItemTable::Sub_MenuSelectButtonB(MenuPortItem* item, MenuParts* parent, short bid, float x, float y) {
	MenuParts* menuParts = MenuParts::CreateButton(170.f, 24.f, bid, 16);
	menuParts->Build(4, 7, x, 4.f, y, parent->transform());
	menuParts->AddTextMesh(Vector3(0.f, 4.f, -1.5f), 9.5f, TextAlignment::Left, TextAnchor::MiddleCenter, 1.2f);
	item->SetTableForItemParam(bid, 0, item->AddParts(menuParts), 1);
	return menuParts->transform();
}

MenuPortItem* MenuPortItemTable::Make_Status_Detail(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(386 + type, 6, 0.f, 0.f, -2.f);
	short partsNo = menuPortItem->AddParts(menuParts);
	if (GetLangages::m_langagesNumber != 0)
	{
		MenuParts::APPLY_HERO = 1;
	}
	menuParts->AddTextMesh(7, -160.f, 4.f, 535.f, 9.f, TextAlignment::Center, TextAnchor::MiddleCenter);
	menuParts->AddTextMesh(7, 64.f, 4.f, 535.f, 9.f, TextAlignment::Center, TextAnchor::MiddleCenter);
	if (type == 0)
	{
		menuParts->AddTextMesh(7, -216.f, 4.f, 502.f, 9.5f, TextAlignment::Left, TextAnchor::UpperLeft, 1.18f);
		menuParts->AddTextMesh(7, 12.f, 4.f, 502.f, 9.5f, TextAlignment::Left, TextAnchor::UpperLeft, 1.18f);
	}
	else
	{
		menuParts->AddTextMesh(7, -200.f, 4.f, 502.f, 9.5f, TextAlignment::Left, TextAnchor::UpperLeft, 1.18f);
		menuParts->AddTextMesh(7, 20.f, 4.f, 502.f, 9.5f, TextAlignment::Left, TextAnchor::UpperLeft, 1.18f);
	}
	menuPortItem->SetTableForItemParam(0, 0, partsNo, 1);
	menuPortItem->SetTableForItemParam(0, 1, partsNo, 2);
	menuPortItem->SetTableForItemParam(0, 2, partsNo, 3);
	menuPortItem->SetTableForItemParam(0, 3, partsNo, 4);
	if (type != 0)
	{
		MenuParts* menuParts2 = MenuParts::CreateButton(70.5f, 23.5f, 1, 16);
		menuParts2->Build(4, 7, 99.f, 4.f, 34.f);
		menuParts2->AddTextMesh(Vector3(0.f, 8.f, 0.f), 9.f, TextAlignment::Center, TextAnchor::MiddleCenter);
		menuPortItem->SetTableForItemParam(1, 0, menuPortItem->AddParts(menuParts2), 1);
		menuParts2->transform()->SetParent(menuParts->transform());
		if (type == 2)
		{
			GameObject* gameObject = menuParts->AddTextMesh(7, -90.f, 4.f, 35.f, 9.5f, TextAlignment::Center, TextAnchor::MiddleCenter);
			menuParts2 = MenuParts::CreateButtonIcon(10, 0, 1.f, -1, 4);
			menuParts2->Build(4, 7, -180.f, 4.f, 35.f, gameObject->transform);
			menuPortItem->AddParts(menuParts2);
			menuParts2 = MenuParts::CreateButtonIcon(10, 1, 1.f, -1, 8);
			menuParts2->Build(4, 7, 0.f, 4.f, 35.f, gameObject->transform);
			menuPortItem->AddParts(menuParts2);
			menuPortItem->SetTableForItemParam(2, 0, partsNo, 5);
		}
	}
	Sub_BackButton(menuPortItem)->transform()->SetParent(menuParts->transform());
	return menuPortItem;
}

short MenuPortItemTable::Sub_StatusButton(MenuPortItem* item, short bid, float w, float h, float x, float y, float z, Transform* parent) {
	MenuParts* menuParts = MenuParts::CreateButton(w, h, bid, 16);
	menuParts->Build(4, 7, x, y, z, parent);
	menuParts->AddTextMesh(Vector3(0.f, 8.f, 0.f), 9.f, TextAlignment::Center, TextAnchor::MiddleCenter);
	menuParts->SetEnableButtonTextColorChange();
	short num = item->AddParts(menuParts);
	item->SetTableForItemParam(bid, 0, num, 1);
	item->SetTableForItemParam(bid, 1, num, 0);
	return num;
}

MenuPortItem* MenuPortItemTable::Make_TargetCharaList2(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = Sub_BackButton(menuPortItem);
	for (short num = 0; num < 2; num++)
	{
		MenuParts* menuParts2 = MenuParts::CreateButton(120.f, 92.75f, num, 16);
		menuParts2->ChangeParts(1);
		menuParts2->AddIcon(0, 12.f, 2.f, 0.f, 0, false, 0.95f);
		menuParts2->ChangeParts(13, true);
		Material* nowMaterial = menuParts2->m_maker->GetNowMaterial();
		menuParts2->AddIcon(0, 45.f, 2.f, 0.f, 0, false, 1.1f);
		menuParts2->AddIcon(0, 45.f, 2.f, -18.f, 0, false, 1.1f);
		menuParts2->Build(0, 8, -222.25f, 4.f, 408 - 147 * num, menuParts->transform());
		if (GetLangages::m_langagesNumber != 0)
		{
			MenuParts::APPLY_HERO = 1;
		}
		menuParts2->AddTextMesh(Vector3(102.f, 4.f, -15.f), 9.5f, TextAlignment::Center, TextAnchor::UpperCenter);
		menuParts2->AddTextMesh(Vector3(8.f, 4.f, -45.f), 9.f);
		menuParts2->AddTextMesh(Vector3(8.f, 4.f, -64.f), 9.f);
		menuParts2->AddTextMesh(Vector3(2.f, 4.f, -2.f), 8.5f);
		short partsNo = menuPortItem->AddParts(menuParts2);
		menuPortItem->SetTableForCode(num, partsNo);
		menuPortItem->SetTableForItemParam(num, 0, partsNo, 1);
		menuPortItem->SetTableForItemParam(num, 1, partsNo, 4);
		menuPortItem->SetTableForItemParam(num, 2, partsNo, 5);
		menuPortItem->SetTableForItemParam(num, 3, partsNo, 6);
		menuPortItem->SetTableForItemParam(num, 4, partsNo, 0);
		menuPortItem->SetTableForItemParam(num, 5, partsNo, 7);
		menuPortItem->SetTableForItemParamTextColorChanger(num, 6, menuParts2);
		menuPortItem->SetTableForItemParam(num, 7, std::make_shared<StatusIconChanger>(nowMaterial, menuParts2->m_list[2], menuParts2->m_list[3]));
	}
	return menuPortItem;
}

void MenuPortItemTable::Sub_ShopCharaButton2(MenuPortItem* item, MenuParts* parent, short no, float x, float y) {
	MenuParts* menuParts = MenuParts::CreateButton(128.f, 105.f, no, 16);
	menuParts->ChangeParts(1);
	menuParts->AddIcon(0, 10.f, 2.f, -4.f, 0, false);
	menuParts->ChangeParts(13, true);
	Material* nowMaterial = menuParts->m_maker->GetNowMaterial();
	menuParts->AddIcon(0, 46.f, 2.f, 0.f, 0, false, 1.1f);
	menuParts->AddIcon(0, 46.f, 2.f, -18.f, 0, false, 1.1f);
	menuParts->Build(4, 7, x, 4.f, y, parent->transform());
	if (GetLangages::m_langagesNumber != 0)
	{
		MenuParts::APPLY_HERO = 1;
	}
	menuParts->AddTextMesh(Vector3(24.f, 4.f, 49.f), 9.5f, TextAlignment::Center, TextAnchor::UpperCenter);
	menuParts->AddTextMesh(Vector3(-64.f, 4.f, 16.5f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.1f);
	menuParts->AddTextMesh(Vector3(-64.f, 4.f, -4.5f), 9.f, TextAlignment::Left, TextAnchor::UpperLeft, 1.1f);
	menuParts->AddTextMesh(Vector3(-75.5f, 4.f, 64.f), 9.f);
	short partsNo = item->AddParts(menuParts);
	item->SetTableForCode(no, partsNo);
	item->SetTableForItemParam(no, 0, partsNo, 1);
	item->SetTableForItemParam(no, 1, partsNo, 4);
	item->SetTableForItemParam(no, 2, partsNo, 5);
	item->SetTableForItemParam(no, 3, partsNo, 6);
	item->SetTableForItemParam(no, 4, partsNo, 0);
	item->SetTableForItemParam(no, 5, partsNo, 7);
	item->SetTableForItemParamTextColorChanger(no, 6, menuParts);
	item->SetTableForItemParam(no, 7, std::make_shared<StatusIconChanger>(nowMaterial, menuParts->m_list[2], menuParts->m_list[3]));
}

MenuPortItem* MenuPortItemTable::Make_ShopPicture(short port, short type) {
	MenuPortItem* item = new MenuPortItem(port, type);
	auto image = std::make_shared<MenuParts*>(nullptr);      // shared by both code lambdas (C# closure variable)
	static const char* const picName[3] = { "Menu/map/yorozu_pic", "Menu/map/yado_pic", "Menu/map/kyokai_pic" };
	item->SetTableForCode(0, [=](short code)
	{
		if (*image == nullptr)
		{
			*image = MenuParts::CreateFromTexture(picName[code], true, 0.75f);
			(*image)->Build(4, Vector3::zero);
			item->AddParts(*image);
		}
	});
	item->SetTableForCode(1, [=](short code)
	{
		if (*image == nullptr) return;
		Color color = (*image)->renderer()->material()->color;
		color.a = 1.f / 31.f * (float)code;
		(*image)->renderer()->material()->color = color;
	});
	return item;
}

MenuPortItem* MenuPortItemTable::Make_DamaRoot(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts;
	if (GetLangages::m_langagesNumber != 0)
	{
		if (GetLangages::m_langagesNumber == 2)
		{
			menuParts = MenuParts::CreateBuildFrameParts(244, 6, 0.f, 0.f, -2.f);
			menuParts->AddTextMesh(Vector3(11.5f, 4.f, 184.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft, 1.1f);
		}
		else
		{
			menuParts = MenuParts::CreateBuildFrameParts(243, 6, 0.f, 0.f, -2.f);
			menuParts->AddTextMesh(Vector3(61.5f, 4.f, 186.f), 9.f, TextAlignment::Left, TextAnchor::MiddleCenter);
		}
	}
	else
	{
		menuParts = MenuParts::CreateBuildFrameParts(243, 6, 0.f, 0.f, -2.f);
		menuParts->AddTextMesh(Vector3(11.5f, 4.f, 186.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	}
	menuPortItem->AddParts(menuParts);
	menuPortItem->SetTableForItemParam(6, 0, menuPortItem->AddParts(menuParts), 1);
	Sub_ShopButton(menuPortItem, menuParts, 9.5f, 0, -100.700005f, 110.5f, 130.f);
	Sub_ShopButton(menuPortItem, menuParts, 9.5f, 1, 100.700005f, 110.5f, 130.f);
	Sub_ShopAbort(menuPortItem, menuParts, 9.5f);
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_DamaList(short port, short type) {
	MenuPortItem* item = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(-1, 6, 0.f, 4.f, -2.f);
	MenuParts* frame_r = MenuParts::CreateBuildFrameParts(389 + (type << 1), 6, 0.f, 0.f, -2.f);
	MenuParts* array[7] = {};
	item->SetTableForItemParam(10, 0, item->AddParts(menuParts), 0);
	item->SetTableForItemParam(10, 1, item->AddParts(frame_r), 0);
	TextMesh* text[5] = {};
	static const DamaTextHint hint[3][5] = {
		{
			DamaTextHint(80.f, 4.f, 512.f, TextAnchor::MiddleCenter, 1.f),
			DamaTextHint(168.f, 4.f, 516.f, TextAnchor::UpperLeft, 1.22f),
			DamaTextHint(168.f, 4.f, 416.f, TextAnchor::UpperLeft, 1.22f),
			DamaTextHint(168.f, 4.f, 316.f, TextAnchor::UpperLeft, 1.22f),
			DamaTextHint(168.f, 4.f, 256.f, TextAnchor::UpperLeft, 1.22f)
		},
		{
			DamaTextHint(80.f, 4.f, 512.f, TextAnchor::MiddleCenter, 1.f),
			DamaTextHint(302.f, 4.f, 505.f, TextAnchor::MiddleCenter, 1.f),
			DamaTextHint(168.f, 4.f, 470.f, TextAnchor::UpperLeft, 1.28f),
			DamaTextHint(0.f, FLT_MAX, 0.f, TextAnchor::UpperLeft, 1.f),
			DamaTextHint(0.f, FLT_MAX, 0.f, TextAnchor::UpperLeft, 1.f)
		},
		{
			DamaTextHint(80.f, 4.f, 524.f, TextAnchor::MiddleCenter, 1.f),
			DamaTextHint(302.f, 4.f, 532.f, TextAnchor::MiddleCenter, 1.f),
			DamaTextHint(168.f, 4.f, 502.5f, TextAnchor::UpperLeft, 1.5f),
			DamaTextHint(168.f, 4.f, 218.f, TextAnchor::UpperLeft, 1.25f),
			DamaTextHint(168.f, 4.f, 115.f, TextAnchor::UpperLeft, 1.25f)
		}
	};
	text[0] = frame_r->AddTextMesh(hint[0][0].pos, 8.8f, TextAlignment::Left, TextAnchor::MiddleCenter)->GetComponent<TextMesh>();
	text[1] = frame_r->AddTextMesh(hint[0][1].pos, 8.8f)->GetComponent<TextMesh>();
	text[2] = frame_r->AddTextMesh(hint[0][2].pos, 8.8f)->GetComponent<TextMesh>();
	text[3] = frame_r->AddTextMesh(hint[0][3].pos, 8.8f)->GetComponent<TextMesh>();
	text[4] = frame_r->AddTextMesh(hint[0][4].pos, 8.8f)->GetComponent<TextMesh>();
	item->SetTableForItemParam(20, 0, 1, 1);
	item->SetTableForItemParam(20, 1, 1, 2);
	item->SetTableForItemParam(20, 2, 1, 3);
	item->SetTableForItemParam(20, 3, 1, 4);
	item->SetTableForItemParam(20, 4, 1, 5);
	MenuParts* menuParts2 = MenuParts::CreateBuildTextMenu(8, -146.f, 8.f, 99.f, frame_r->transform(), 9.5f, TextAlignment::Center, TextAnchor::MiddleCenter);
	short partsNo;
	item->SetTableForCode(21, partsNo = item->AddParts(menuParts2));
	item->SetTableForItemParam(21, 0, partsNo, 0);
	MenuParts* menuParts3 = MenuParts::CreateButtonIcon(10, 0, 1.f, -1, 4);
	menuParts3->Build(4, 8, -235.5f, 4.f, 99.f, menuParts2->transform());
	item->AddParts(menuParts3);
	MenuParts* menuParts4 = MenuParts::CreateButtonIcon(10, 1, 1.f, -1, 8);
	menuParts4->Build(4, 8, -56.2f, 4.f, 99.f, menuParts2->transform());
	item->AddParts(menuParts4);
	item->SetTableForCode(10, [=](short code)
	{
		frame_r->m_list[0]->m_intChanger(389 + code);
		item->SetItemCode(9, (code == 2) ? ((short)1) : ((short)0));
		item->SetItemCode(21, (code != 2) ? ((short)1) : ((short)0));
		for (int i = 0; i < 5; i++)
		{
			const DamaTextHint& damaTextHint = hint[code][i];
			text[i]->transform()->localPosition = damaTextHint.pos;
			text[i]->anchor = (int)damaTextHint.anchor;
			text[i]->lineSpacing = damaTextHint.lineSpacing * MenuParts::BIAS_FONT_LINE;
		}
	});
	for (short num = 0; num < 7; num++)
	{
		array[num] = MenuParts::CreateButton(120.f, 16.f, num, 16);
		array[num]->AddTextMesh(Vector3(0.f, 4.f, 0.f), 9.f, TextAlignment::Center, TextAnchor::MiddleCenter);
		array[num]->Build(4, 6, 80.f, 8.f, 404.f - 51.8f * (float)num, menuParts->transform());
		item->SetTableForCode(num, partsNo = item->AddParts(array[num]));
		item->SetTableForItemParam(num, 0, partsNo, 1);
		item->SetTableForItemParam(num, 1, partsNo, 0);
	}
	MenuParts* up = MenuParts::CreateButton(120.f, 24.f, -1, 1);
	up->ChangeParts(8, false, true);
	up->AddIcon(4, 0.f, 8.f, 0.f, 0, false, 0.5f);
	up->Build(4, 6, 80.f, 4.f, 462.5f, menuParts->transform());
	item->AddParts(up);
	MenuParts* menuParts5 = MenuParts::CreateButton(120.f, 24.f, -1, 2);
	menuParts5->ChangeParts(8, false, true);
	menuParts5->AddIcon(4, 0.f, 8.f, 0.f, 1, false, 0.5f);
	menuParts5->Build(4, 6, 80.f, 4.f, 34.f, menuParts->transform());
	item->AddParts(menuParts5);
	item->SetTableForCode(7, [=](short code)
	{
		up->transform()->setPosition(eIndent::CalcScreenPosition(6, 80.f, 4.f, 462.5f - 51.8f * (float)code));
	});
	MenuParts* menuParts6 = MenuParts::CreateButton(64.f, 18.f, 9, 16);
	menuParts6->Build(4, 7, 99.f, 4.f, 34.f, frame_r->transform());
	menuParts6->AddTextMesh(Vector3(0.f, 4.f, -0.15f), 9.f, TextAlignment::Center, TextAnchor::MiddleCenter);
	item->SetTableForCode(9, partsNo = item->AddParts(menuParts6));
	item->SetTableForItemParam(9, 0, partsNo, 1);
	Sub_BackButton(item)->transform()->SetParent(frame_r->transform());
	return item;
}

MenuPortItem* MenuPortItemTable::Make_BlackSmithItemList(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = Sub_BackButton(menuPortItem);
	MenuParts* array[2] = {};
	BlackSmith_TextHint blackSmith_TextHint(0.f, 0.f, 0.f, TextAnchor::UpperLeft);
	if (GetLangages::m_langagesNumber == 1)
	{
		blackSmith_TextHint = BlackSmith_TextHint(204.f, 268.f, 8.5f, TextAnchor::MiddleCenter);
	}
	else
	{
		blackSmith_TextHint = ((GetLangages::m_langagesNumber != 2) ? BlackSmith_TextHint(175.f, 268.f, 9.f, TextAnchor::MiddleLeft) : BlackSmith_TextHint(204.f, 268.f, 9.f, TextAnchor::MiddleCenter));
	}
	for (short num = 0; num < 4; num++)
	{
		Sub_ShopItemButton(menuPortItem, num, menuParts->transform());
		MenuParts* menuParts2 = menuPortItem->m_partsList[(short)(num + 1)];
		menuPortItem->SetTableForItemParam(num, 5, menuParts2->m_button);
		menuParts2->SetEnableButtonTextColorChange();
	}
	Sub_StatusButton(menuPortItem, 4, 180.f, 24.f, 44.f, 4.f, 34.f, menuParts->transform());
	MenuParts* parts = MenuParts::CreateBuildTextMenu(6, blackSmith_TextHint.xpos, 4.f, 471.f, menuParts->transform(), blackSmith_TextHint.tsize, TextAlignment::Left, blackSmith_TextHint.textA, 1.25f);
	array[0] = MenuParts::CreateBuildTextMenu(6, blackSmith_TextHint.xpos2, 4.f, 508.f, menuParts->transform(), blackSmith_TextHint.tsize, TextAlignment::Left, TextAnchor::UpperLeft, 1.9f);
	array[1] = MenuParts::CreateBuildTextMenu(6, blackSmith_TextHint.xpos2 + 170.f, 4.f, 490.f, menuParts->transform(), blackSmith_TextHint.tsize, TextAlignment::Right, TextAnchor::UpperRight, 1.9f);
	menuPortItem->SetTableForItemParam(5, 0, menuPortItem->AddParts(parts), 0);
	menuPortItem->SetTableForItemParam(6, 0, menuPortItem->AddParts(array[0]), 0);
	menuPortItem->SetTableForItemParam(6, 1, menuPortItem->AddParts(array[1]), 0);
	return menuPortItem;
}

MenuPortItem* MenuPortItemTable::Make_ContestRoot(short port, short type) {
	MenuPortItem* menuPortItem = new MenuPortItem(port, type);
	MenuParts* menuParts = MenuParts::CreateBuildFrameParts(420, 6, 0.f, 0.f, -2.f);
	if (GetLangages::m_langagesNumber == 2)
	{
		menuParts->AddTextMesh(Vector3(7.f, 4.f, 256.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	}
	else
	{
		menuParts->AddTextMesh(Vector3(11.5f, 4.f, 256.f), 9.f, TextAlignment::Left, TextAnchor::MiddleLeft);
	}
	menuPortItem->SetTableForItemParam(6, 0, menuPortItem->AddParts(menuParts), 1);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 0, -107.200005f, 180.75f);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 1, 107.200005f, 180.75f);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 2, -107.200005f, 110.25f);
	Sub_MenuSelectButtonB(menuPortItem, menuParts, 3, 107.200005f, 110.25f);
	Sub_ShopAbort(menuPortItem, menuParts, 9.5f);
	return menuPortItem;
}

