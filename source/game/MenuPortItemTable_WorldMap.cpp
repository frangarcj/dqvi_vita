// game/MenuPortItemTable_WorldMap.cpp -- OWNER: WP4b.  Make_WorldLargeMap + LoadLargeWorldMap + MAP_DIFF (C# MenuPortItemTable.cs 276-310, 2560-2626).
#include "game/MenuPortItemTable.hpp"
#include "utils/logger.h"

namespace {
// DQ6: the "revealed region" patches are stored in the same RGB24 resource as the map, after the 1024*1024*3 image bytes (MAP_DIFF.m_offset).
struct MAP_DIFF {
  int m_offset, m_x, m_y, m_width, m_height;
  void Apply(std::vector<Color32>& dst, const std::vector<uint8_t>& src) const {
    int num = 1024 * m_y + m_x;
    int num2 = 0;
    size_t offset = (size_t)m_offset;
    while (num2 < m_height) {
      int num3 = 0;
      int num4 = num;
      while (num3 < m_width && offset + 3 <= src.size()) {
        dst[num4].r = src[offset++];
        dst[num4].g = src[offset++];
        dst[num4].b = src[offset++];
        num3++;
        num4++;
      }
      num2++;
      num += 1024;
    }
  }
};
const MAP_DIFF c_mapDiff[8] = {
  { 3145728, 288, 128, 32, 32 }, { 3148800, 608, 320, 64, 32 }, { 3154944, 864, 384, 64, 64 }, { 3167232, 160, 160, 96, 64 },
  { 3185664, 96, 448, 64, 64 }, { 3197952, 352, 768, 64, 64 }, { 3210240, 768, 736, 64, 64 }, { 3145728, 512, 576, 32, 64 } };

Texture2D* LoadLargeWorldMap(short flag) {
  static const char* const names[2] = { "dq6ds_ulmap0", "dq6ds_dlmap0" };
  Texture2D* texture2D = new Texture2D(1024, 1024, TextureFormat::RGB24, false);
  std::vector<Color32> array2(1048576, Color32(0, 0, 0, 255));
  std::vector<uint8_t> bytes;
  TextAsset* textAsset = Resources::Load<TextAsset>(std::string("Menu/map/") + names[flag & 1]);
  if (textAsset) {
    bytes = textAsset->bytes;      // the C# keeps using .bytes after UnloadAsset: copy before the asset is deleted
    Resources::UnloadAsset(textAsset);
  } else l_error("LoadLargeWorldMap: Menu/map/%s missing", names[flag & 1]);
  size_t num = 0;
  for (int i = 0; i < 1048576 && num + 3 <= bytes.size(); i++) {
    array2[i].r = bytes[num++];
    array2[i].g = bytes[num++];
    array2[i].b = bytes[num++];
  }
  for (int j = 0; j < 8; j++)
    if ((flag & (2 << j)) != 0) c_mapDiff[j].Apply(array2, bytes);
  texture2D->SetPixels32(array2.data(), (int)array2.size());
  texture2D->Apply();
  return texture2D;
}
}  // namespace

MenuPortItem* MenuPortItemTable::Make_WorldLargeMap(short port, short type) {
  struct State { Vector2 pos; MenuParts* map = nullptr; };
  auto st = std::make_shared<State>();
  MenuPortItem* item = new MenuPortItem(port, type);
  MenuParts* menuParts = MenuParts::CreateWindow0(430.f, 319.5f);
  MenuParts* menuParts2 = MenuParts::Create(3);
  item->SetTableForCode(0, [st, item](short flag) {
    Texture2D* texture2D = LoadLargeWorldMap(flag);
    st->map = MenuParts::CreateFromTextureWindow(texture2D, 256, 192);
    st->map->Build(0, 0, 2.f, 12.f, -2.f);
    st->map->transform()->localScale = Vector3(0.99f, 0.99f, 0.99f);
    st->map->renderer()->material()->SetTextureScale("_MainTex", Vector2(0.25f, 0.1875f));
    item->AddParts(st->map);
    st->map->m_uol.Add(texture2D);
  });
  item->SetTableForCode(1, [st](short posx) {
    st->pos.x = (float)posx / 1024.f - 0.125f;
    if (st->map) st->map->renderer()->material()->SetTextureOffset("_MainTex", st->pos);
  });
  item->SetTableForCode(2, [st](short posy) {
    st->pos.y = (float)(posy - 1024) / 1024.f + 3.f / 32.f;
    if (st->map) st->map->renderer()->material()->SetTextureOffset("_MainTex", st->pos);
  });
  menuParts->Build(0, 0, -2.f, 0.f, 2.f);
  item->AddParts(menuParts);
  menuParts2->AddIcon(Vector3::zero, 31, true);
  menuParts2->Build(6, 1, 0.f, 16.f, -168.75f);
  menuParts2->transform()->SetParent(menuParts->transform());
  item->AddParts(menuParts2);
  return item;
}
