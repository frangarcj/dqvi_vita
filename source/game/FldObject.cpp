// game/FldObject.cpp -- OWNER: WP5b.  Port of re/cs_out/Assembly-CSharp/FldObject.cs (2607 lines), same member order and numeric semantics (float math in the same
// order, int16 fields kept as int16_t). Cross-checks: re/arch/05_PORTING_MAP.md (FldObject row), 04_SHADERS.md section 3.2.
//
// Differences from the C# (all of them defensive, none changes a working path):
//  * every array index / null that would throw in Mono (and abort the rest of that Update in Unity) is guarded instead,
//  * Texture2D.format == RGBA32 is tested on Texture2D::origFormat (the pack may store an RGBA32 source as RGBA4444),
//  * Material.renderQueue == 3000 is tested on the effective queue (custom queue, else the shader's default),
//  * `mesh` reads use sharedMesh (no per-model instance copy of the mesh just to look at colours / vertices),
//  * Material / Mesh pointers kept across frames are checked with engine::IsLive() before use (instances can be swept after UnloadUnusedAssets).
//
// DQ6 delta (FldObject.cs of Dragon Quest VI): shaders cached in SystemInit (s_shader*), the `.fld` prefab is no longer re-shaded by init_model (the pack materials already carry
// Custom/fld_*), vertex-animation shapes live in FLD_MESH_VTX/FLD_VTX_DATA (copied streams) instead of child GameObjects of every instance, motions carry an `updater` + UpdateChecker,
// event camera first-key/back move, FixSlotPosition. BitArray = std::vector<bool>. Deep copies (FLD_MESH_VTX mesh/materials) are owned by m_mesh_vtx_all and destroyed in Term.
#include "game/Layout.hpp"
#include "game/FldObject.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include "engine/engine_internal.hpp"
#include "game/ChunkFile.hpp"
#include "utils/logger.h"

using miniunity::engine::IsLive;

namespace {
inline bool Live(Object* o) { return o && IsLive(o) && !o->destroyed; }
std::string D3(int v) { char b[16]; snprintf(b, sizeof(b), "%03d", v); return b; }
Renderer* RendererOf(Transform* t) { return t ? t->GetComponent<Renderer>() : nullptr; }
std::vector<Material*> MaterialsOf(Transform* t) { Renderer* r = RendererOf(t); return r ? r->materials() : std::vector<Material*>(); }
int EffectiveQueue(Material* m) { return m->renderQueue >= 0 ? m->renderQueue : (m->shader ? m->shader->DefaultQueue() : 2000); }
void SetSampler(Texture* t, FilterMode f, TextureWrapMode w, bool setWrap) {
  if (!t) return;
  bool changed = t->filterMode != f || (setWrap && t->wrapMode != w);
  t->filterMode = f; if (setWrap) t->wrapMode = w;
  if (changed) if (Texture2D* t2 = dynamic_cast<Texture2D*>(t)) if (t2->glId) t2->ApplySampler();
}
bool TexNameHas(Texture* t, const char* s) { return t && t->name.find(s) != std::string::npos; }
std::vector<Material*> SharedMats(Transform* t) { Renderer* r = RendererOf(t); return r ? r->mats : std::vector<Material*>(); }      // C# renderer.sharedMaterials
Color32 Color32Lerp(Color32 a, Color32 b, float t) {
  t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
  return Color32((uint8_t)(a.r + (b.r - a.r) * t), (uint8_t)(a.g + (b.g - a.g) * t), (uint8_t)(a.b + (b.b - a.b) * t), (uint8_t)(a.a + (b.a - a.a) * t));
}
}  // namespace

Shader* FldObject::s_shaderAtest = nullptr; Shader* FldObject::s_shaderNormal = nullptr; Shader* FldObject::s_shaderTrans = nullptr; Shader* FldObject::s_shaderTransZ = nullptr;

void FldObject::SystemInit() {
  Object::DontDestroyOnLoad(s_shaderAtest = Shader::Find("Custom/fld_atest"));
  Object::DontDestroyOnLoad(s_shaderNormal = Shader::Find("Custom/fld_normal"));
  Object::DontDestroyOnLoad(s_shaderTrans = Shader::Find("Custom/fld_trans"));
  Object::DontDestroyOnLoad(s_shaderTransZ = Shader::Find("Custom/fld_transz"));
}

FldObject::BitArray FldObject::GetTransMaterialFlag(const std::vector<Material*>& materials) {
  BitArray bitArray(materials.size(), false);
  int num = 0;
  for (Material* material : materials) bitArray[num++] = material && material->mainTexture && material->mainTexture->name.find("tz_") != std::string::npos;
  return bitArray;
}

FldObject::FLD_VTX_DATA::FLD_VTX_DATA(Mesh* src, int flag) {
  if (!src) return;
  if (btst(flag, 536870912)) { vertices = src->vertices; has_vertices = true; }
  if (btst(flag, 1073741824)) { uv = src->uv; has_uv = true; }
  if (btst(flag, 268435456)) { colors32 = src->colors32; has_colors32 = true; }
}

FldObject::FLD_MESH_VTX::FLD_MESH_VTX(Transform* src, int flag) {
  int childCount = src->GetChildCount();
  MeshFilter* mf = src->GetComponent<MeshFilter>();
  if (mf && mf->sharedMesh) { mesh = Object::Instantiate(mf->sharedMesh); if (mesh) mesh->engineOwned = false; }   // own copy: the prefab (pack) mesh may be swept once the prefab clone is destroyed
  for (Material* m : SharedMats(src)) { Material* c = m ? Object::Instantiate(m) : nullptr; if (c) c->engineOwned = false; materials.push_back(c); }
  transbits = GetTransMaterialFlag(materials);
  vtxs.resize(childCount);
  for (int i = 0; i < childCount; i++) {
    MeshFilter* cf = src->GetChild(i)->GetComponent<MeshFilter>();
    vtxs[i] = std::make_shared<FLD_VTX_DATA>(cf ? cf->sharedMesh : nullptr, flag);
  }
}

std::vector<Material*> FldObject::FLD_MESH_VTX::CloneMaterials() {
  std::vector<Material*> array = materials;
  for (size_t i = 0; i < array.size(); i++) if (array[i]) { Material* c = Object::Instantiate(array[i]); if (c) c->engineOwned = true; array[i] = c; }
  return array;
}

std::shared_ptr<FldObject::FLD_MESH_VTX> FldObject::NewMeshVtx(Transform* src, int flag) {
  auto v = std::make_shared<FLD_MESH_VTX>(src, flag);
  m_mesh_vtx_all.push_back(v);
  return v;
}

// `meshFilter.mesh = Object.Instantiate(src) as Mesh`: the filter owns the new instance (a later `.mesh` read returns it, no second copy)
void FldObject::SetMeshInstance(FLD_MAP_OBJ* o, Mesh* src) {
  if (!o->meshFilter || !src) return;
  Mesh* m = Object::Instantiate(src);
  if (!m) return;
  m->engineOwned = true; m->instanceOwner = o->meshFilter; m->packId = 0;
  o->meshFilter->setMesh(m); o->meshFilter->meshIsInstance = true;
}

// ------------------------------------------------------------------------------------------------ small data types
std::shared_ptr<FldObject::FLD_MOTION> FldObject::FLD_MOTION::Clone() const {
  auto m = std::make_shared<FLD_MOTION>();
  m->flag = flag; m->nkey = nkey; m->repeat_num = repeat_num; m->key_size = key_size; m->cur_frame = cur_frame; m->end_frame = end_frame;
  m->obj_id = obj_id; m->_start_delay = _start_delay; m->_repeat_num = _repeat_num; m->key = key;
  m->updater = updater;
  if (ucheck) m->ucheck = std::make_shared<UpdateChecker>();
  return m;
}

FldObject::FldObject() { m_scale = Vector3::one; m_color = Color::white; }
FldObject::~FldObject() {}

Quaternion FldObject::rotateXZY(Vector3 rot) {
  Quaternion quaternion = Quaternion::AngleAxis(0.f - rot.x, Vector3::right);
  Quaternion quaternion2 = Quaternion::AngleAxis(rot.y, Vector3::up);
  Quaternion quaternion3 = Quaternion::AngleAxis(0.f - rot.z, Vector3::forward);
  return quaternion2 * quaternion * quaternion3;
}

// ------------------------------------------------------------------------------------------------ cameras
bool FldObject::SetCameraNo(int no, int idx) {
  FLD_MOTION* mot = nullptr;
  if (!m_emv_mot || no > (int)m_emv_mot->size() || no < 0) {
    SetCameraPos(0.f, 0.f, 0.f, idx); SetCameraCent(0.f, 0.f, 1.f, idx); SetCameraUp(0.f, 1.f, 0.f, idx);
    return false;
  }
  m_camera_no[idx] = no;
  if (no > 0) mot = (*m_emv_mot)[no - 1].get();
  if (mot && mot->repeat_num != 0 && mot->nkey != 0 && mot->key && !mot->key->empty()) {
    mot->repeat_num = (int16_t)mot->_repeat_num;
    mot->start_delay = (int16_t)mot->_start_delay;
    mot->cur_frame = 0;
    s_camera_idx = idx;
    emv_func((*mot->key)[0].get(), (*mot->key)[0].get(), 0.f);
  } else {
    SetCameraPos(0.f, 0.f, 0.f, idx); SetCameraCent(0.f, 0.f, 1.f, idx); SetCameraUp(0.f, 1.f, 0.f, idx);
  }
  return true;
}
void FldObject::SetCameraPos(float x, float y, float z, int idx) { m_x32_camera_pos[idx] = Vector3(x, y, z); }
void FldObject::SetCameraCent(float x, float y, float z, int idx) { m_x32_camera_tag[idx] = Vector3(x, y, z); }
void FldObject::SetCameraUp(float x, float y, float z, int idx) { m_x32_camera_vec[idx] = Vector3(x, y, z); }
void FldObject::SetCameraPos(Vector3 pos, int idx) { m_x32_camera_pos[idx] = pos; }
void FldObject::SetCameraCent(Vector3 cent, int idx) { m_x32_camera_tag[idx] = cent; }
void FldObject::SetCameraUp(Vector3 up, int idx) { m_x32_camera_vec[idx] = up; }

// ------------------------------------------------------------------------------------------------ map objects
FldObject::FLD_MAP_OBJ* FldObject::GetMapObjPtr(int obj_id) {
  if (obj_id < 0 || obj_id >= m_map.mobj || obj_id >= (int)m_obj_tbl.size()) return nullptr;
  if (m_obj_tbl[obj_id] < 0) return nullptr;
  if (m_obj_tbl[obj_id] >= (int)m_map_objs.size()) return nullptr;
  return m_map_objs[m_obj_tbl[obj_id]].get();
}
int FldObject::GetMapObjUid(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o ? o->uid : 0; }

void FldObject::set_obj_material_alpha(FLD_MAP_OBJ* obj, float alpha) {
  Shader* shader = s_shaderTrans;
  if (btst(obj->flag, 134217728)) shader = s_shaderTransZ;
  (void)shader;                                                  // C#: computed but the colour<1 branch uses s_shaderTrans
  int num = 0;
  const BitArray& transbits = obj->transbits;
  for (Material* material : MaterialsOf(obj->model)) {
    Color color = material->GetColor("_OrgColor");
    color.a *= alpha;
    if (color.a < 1.f) {
      material->shader = s_shaderTrans;
    } else {
      material->color = color;
      set_shader(material);
    }
    if (num >= (int)transbits.size() || !transbits[num]) color = color * m_color;
    num++;
    material->color = color;
  }
}

void FldObject::SetMapObjAlpha(int obj_id, int alpha, int keep_priority) {
  FLD_MAP_OBJ* o = GetMapObjPtr(obj_id);
  if (o && o->model && alpha >= 0 && alpha <= 31) {
    o->alpha = alpha;
    set_obj_material_alpha(o, (float)alpha / 31.f);
    if (keep_priority != 0) bset(o->flag, 67108864);
  }
}
void FldObject::SetMapObjOnOff(int obj_id, int flag) {
  FLD_MAP_OBJ* o = GetMapObjPtr(obj_id);
  if (!o) return;
  if (flag == 0) { bclr(o->flag, 33554432); obj_visible(o, true); }
  else { bset(o->flag, 33554432); obj_visible(o, false); }
}
void FldObject::SetMapObjPos(int obj_id, Vector3 pos) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); if (o) { o->pos = pos; o->dirty |= 1; } }
void FldObject::SetMapObjRot(int obj_id, Vector3 rot) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); if (o) { o->rot = rot; o->dirty |= 4; } }
void FldObject::SetMapObjScl(int obj_id, Vector3 scl) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); if (o) { o->scl = scl; o->dirty |= 2; } }
Vector3 FldObject::GetMapObjPos(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o ? o->pos : Vector3::zero; }
Vector3 FldObject::GetMapObjRot(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o ? o->rot : Vector3::zero; }
Vector3 FldObject::GetMapObjScl(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o ? o->scl : Vector3::zero; }
Vector3 FldObject::GetMapObjDispPos(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o && o->model ? o->model->position() : Vector3::zero; }
Vector3 FldObject::GetMapObjDispRot(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o && o->model ? o->model->rotation().eulerAngles() : Vector3::zero; }
Vector3 FldObject::GetMapObjDispScl(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o && o->model ? o->model->localScale : Vector3::zero; }

int FldObject::GetMapObjFrame(int obj_id) {
  FLD_MAP_OBJ* o = GetMapObjPtr(obj_id);
  int result = 0;
  if (o) {
    if (m_pmv_mot && o->pmv_id != -1 && o->pmv_id < (int)m_pmv_mot->size()) result = (*m_pmv_mot)[o->pmv_id]->cur_frame;
    else if (m_has_seq_obj && o->seq_obj_id != -1 && o->seq_obj_id < (int)m_seq_obj.size()) result = m_seq_obj[o->seq_obj_id].cur_frame;
  }
  return result;
}
int FldObject::GetMapObjEndFrame(int obj_id) {
  FLD_MAP_OBJ* o = GetMapObjPtr(obj_id);
  int result = 0;
  if (o) {
    if (m_pmv_mot && o->pmv_id != -1 && o->pmv_id < (int)m_pmv_mot->size()) result = (*m_pmv_mot)[o->pmv_id]->end_frame;
    else if (m_has_seq_obj && o->seq_obj_id != -1 && o->seq_obj_id < (int)m_seq_obj.size()) {
      const FLD_SEQ_OBJ& so = m_seq_obj[o->seq_obj_id];
      if (so.seq_id >= 0 && so.seq_id < (int)m_seq_data.size() && so.grp_id >= 0 && so.grp_id < (int)m_seq_data[so.seq_id]->grp.size())
        result = m_seq_data[so.seq_id]->grp[so.grp_id]->end_frame;
    }
  }
  return result;
}
void FldObject::AddMapObjPos(int obj_id, Vector3 pos) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); if (o) { o->pos = o->pos + pos; o->dirty |= 1; } }
void FldObject::AddMapObjRot(int obj_id, Vector3 rot) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); if (o) { o->rot = o->rot + rot; o->dirty |= 4; } }
void FldObject::AddMapObjScl(int obj_id, Vector3 scl) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); if (o) { o->scl = o->scl + scl; o->dirty |= 2; } }

#define FOR_UID(uid_id, call) \
  for (int i = 0; i < m_map.mobj && i < (int)m_obj_tbl.size(); i++) if (m_obj_tbl[i] >= 0 && m_obj_tbl[i] < (int)m_map_objs.size() && m_map_objs[m_obj_tbl[i]]->uid == (uid_id)) { call; }
void FldObject::SetMapUidAlpha(int uid_id, int alpha, int keep_priority) { FOR_UID(uid_id, SetMapObjAlpha(i, alpha, keep_priority)) }
void FldObject::SetMapUidOnOff(int uid_id, int flag) { FOR_UID(uid_id, SetMapObjOnOff(i, flag)) }
void FldObject::SetMapUidPos(int uid_id, Vector3 pos) { FOR_UID(uid_id, SetMapObjPos(i, pos)) }
void FldObject::SetMapUidRot(int uid_id, Vector3 rot) { FOR_UID(uid_id, SetMapObjRot(i, rot)) }
void FldObject::SetMapUidScl(int uid_id, Vector3 scl) { FOR_UID(uid_id, SetMapObjScl(i, scl)) }
void FldObject::AddMapUidPos(int uid_id, Vector3 pos) { FOR_UID(uid_id, AddMapObjPos(i, pos)) }
void FldObject::AddMapUidRot(int uid_id, Vector3 rot) { FOR_UID(uid_id, AddMapObjRot(i, rot)) }
void FldObject::AddMapUidScl(int uid_id, Vector3 scl) { FOR_UID(uid_id, AddMapObjScl(i, scl)) }
#undef FOR_UID

void FldObject::SetVanishFlag(int flag) { m_vanish_flag = flag; }

int FldObject::SetEventAnimation(int no) {
  if (!m_has_ean || no < 0 || no > (int)m_ean.size()) return 0;
  m_event_anim_id = no;
  if (no == 0) {
    int num = 0;
    int nobj = m_map.nobj;
    int i;
    for (i = num; i < nobj; i++) ChangeMapTable((int16_t)i, (int16_t)i);
    if (m_map.merge_flg) ChangeMapTable((int16_t)(i - 1), -1);
    for (; i < m_map.mobj; i++) ChangeMapTable((int16_t)i, -1);
    if (m_map.merge_flg) ChangeMapTable((int16_t)(i - 1), (int16_t)(m_map.mobj - 1));
  } else {
    int start = m_ean[no - 1].start;
    int end = m_ean[no - 1].end;
    int num2 = m_map.nobj;
    if (m_map.merge_flg) num2--;
    for (int i = start; i < end; i++) {
      if (i < 0 || i >= (int)m_map_objs.size()) continue;
      ChangeMapTable((int16_t)i, (int16_t)i);
      MapObjAnimReset(i);
      if (m_pmv_mot) update_pmv_one(i);
      for (int j = 0; j < num2 && j < (int)m_map_objs.size(); j++)
        if (m_map_objs[i]->uid != 0 && m_map_objs[i]->uid == m_map_objs[j]->uid) ChangeMapTable((int16_t)j, -1);
    }
    if (m_sra_mot) {
      for (size_t i = 0; i < m_sra_mot->size(); i++) {
        FLD_MOTION* mot = (*m_sra_mot)[i].get();
        if (mot->obj_id > 0 && mot->obj_id == m_event_anim_id) {
          mot->repeat_num = (int16_t)mot->_repeat_num;
          mot->start_delay = (int16_t)mot->_start_delay;
          mot->cur_frame = 0;
          fld_motion_update(mot, nullptr);
        }
      }
    }
    if (m_has_plp && m_has_pam) {
      for (size_t i = 0; i < m_plp_data.size(); i++) {
        FLD_PLP_DATA& plp = m_plp_data[i];
        if (plp.pam_id < 0 || plp.pam_id >= (int)m_pam_data.size()) continue;
        FLD_PAM_DATA& pam = m_pam_data[plp.pam_id];
        if (plp.event_id > 0 && plp.event_id == m_event_anim_id) { pam._cur_key = 0; pam._cur_frame = 0; }
      }
    }
  }
  return 1;
}

int FldObject::SetCommonAnimation(int obj_id, int no) {
  if (!m_has_canim) return 0;
  if (no < 0) return 0;
  if (obj_id <= -1 || obj_id >= (int)m_map_objs.size() || obj_id >= (int)m_obj_tbl.size()) return 0;
  int num = m_obj_tbl[obj_id];
  if (num <= -1 || num >= (int)m_map_objs.size()) return 0;
  FLD_MAP_OBJ* o = m_map_objs[num].get();
  if (o->seq_obj_id == -1 || o->seq_obj_id >= (int)m_seq_obj.size()) return 0;
  if (!o->model) return 0;
  if (no == 0) {
    if (o->mdl_id != o->org_mdl_id) {
      o->cur_seq = o->org_seq;
      if (!o->cur_seq) return 0;
      o->flag &= -1879048193;
      o->flag |= 0x70000000 & (o->flag << 18);
      o->transbits = o->cur_seq->transbits;
      SetMeshInstance(o, o->cur_seq->mesh);
      if (btst(o->flag, 1879048192) && o->meshFilter && o->meshFilter->sharedMesh) o->meshFilter->mesh()->MarkDynamic();
      if (Renderer* r = RendererOf(o->model)) r->setMaterials(o->cur_seq->CloneMaterials());
    }
    o->mdl_id = o->org_mdl_id;
    o->pmv_id = o->org_pmv_id;
    o->dirty = 7;
    fld_set_obj_matrix(o);
    if (o->alpha != 31) set_obj_material_alpha(o, (float)o->alpha / 31.f);
    m_seq_obj[o->seq_obj_id].seq_id = o->org_seq_id;
  } else {
    if (o->canim_id < 0 || o->canim_id >= (int)m_canim.size()) return 0;
    if (no > m_canim[o->canim_id].ndata) return 0;
    const FLD_COMMON_ANIM_DATA& cad = m_canim[o->canim_id].data[no - 1];
    if (o->mdl_id != cad.mdl_id) {
      if (!cad.seq) return 0;
      o->cur_seq = cad.seq;
      o->flag &= -1879048193;
      o->flag |= 0x70000000 & (cad.flag << 18);
      o->transbits = o->cur_seq->transbits;
      SetMeshInstance(o, o->cur_seq->mesh);
      if (Renderer* r = RendererOf(o->model)) r->setMaterials(o->cur_seq->CloneMaterials());
      if (btst(o->flag, 1879048192) && o->meshFilter && o->meshFilter->sharedMesh) o->meshFilter->mesh()->MarkDynamic();
      o->dirty = 7;
      fld_set_obj_matrix(o);
    }
    o->mdl_id = cad.mdl_id;
    o->pmv_id = cad.pmv_id;
    if (o->alpha != 31) set_obj_material_alpha(o, (float)o->alpha / 31.f);
    if (o->pmv_id != -1 && m_pmv_mot && o->pmv_id < (int)m_pmv_mot->size()) o->m_motion = (*m_pmv_mot)[o->pmv_id]->Clone();
    FLD_SEQ_OBJ& so = m_seq_obj[o->seq_obj_id];
    if (cad.seq_obj_id == -1 || cad.seq_obj_id >= (int)m_seq_obj.size()) {
      so.seq_id = -1;
    } else {
      const FLD_SEQ_OBJ& so2 = m_seq_obj[cad.seq_obj_id];
      so.seq_id = so2.seq_id; so.grp_id = so2.grp_id; so.start_delay = so2.start_delay; so.repeat_delay = so2.repeat_delay;
      so.repeat_num = so2.repeat_num; so._repeat_num = so2._repeat_num; so.cur_frame = 0;
    }
  }
  if (o->ucheck_seq) o->ucheck_seq->Clear();
  if (o->ucheck_pmv) o->ucheck_pmv->Clear();
  int num2 = 0;
  const BitArray& transbits = o->transbits;
  for (Material* material : SharedMats(o->model)) {
    if (num2 < (int)transbits.size() && transbits[num2]) material->color = material->GetColor("_OrgColor");
    else material->color = material->GetColor("_OrgColor") * m_color;
    num2++;
  }
  o->canim_no = (int16_t)no;
  return 1;
}

int FldObject::GetEventAnimationNum() { return m_has_ean ? (int)m_ean.size() : 0; }
int FldObject::GetCommonAnimationNo(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o ? o->canim_no : -1; }

int FldObject::IsCommonAnimationEnd(int obj_id) {
  FLD_MAP_OBJ* o = GetMapObjPtr(obj_id);
  if (!m_has_canim || !o) return 1;
  if (o->canim_id == -1) return 1;
  if (o->pmv_id != -1 && o->m_motion) { if (o->m_motion->repeat_num != 0) return 0; }
  if (o->seq_obj_id != -1 && o->seq_obj_id < (int)m_seq_obj.size()) {
    const FLD_SEQ_OBJ& so = m_seq_obj[o->seq_obj_id];
    if (so.seq_id != -1 && so.repeat_num != 0) return 0;
  }
  return 1;
}

void FldObject::MapObjAnimReset(int obj_id) {
  if (obj_id <= -1 || obj_id >= m_map.mobj || obj_id >= (int)m_obj_tbl.size()) return;
  int num = m_obj_tbl[obj_id];
  if (num <= -1 || num >= m_map.mobj || num >= (int)m_map_objs.size()) return;
  FLD_MAP_OBJ* o = m_map_objs[num].get();
  if (m_has_seq_obj && o->seq_obj_id != -1 && o->seq_obj_id < (int)m_seq_obj.size()) {
    FLD_SEQ_OBJ& so = m_seq_obj[o->seq_obj_id];
    if (so.seq_id != -1) { so.repeat_num = so._repeat_num; so.start_delay = so._start_delay; so.cur_frame = 0; }
  }
  if (m_pmv_mot && o->pmv_id != -1 && o->pmv_id < (int)m_pmv_mot->size()) {
    FLD_MOTION* mot = (*m_pmv_mot)[o->pmv_id].get();
    if (!btst(mot->flag, 4)) { mot->repeat_num = (int16_t)mot->_repeat_num; mot->start_delay = (int16_t)mot->_start_delay; mot->cur_frame = 0; }
  }
}
int FldObject::GetMapObjCommonId(int obj_id) { FLD_MAP_OBJ* o = GetMapObjPtr(obj_id); return o ? o->common_id : -1; }

void FldObject::Pause(int sw) { if (sw != 0) m_flags |= 4; else m_flags &= -5; }
void FldObject::SetDispScale(float sx, float sy, float sz) { m_scale.x = sx; m_scale.y = sy; m_scale.z = sz; }

// ------------------------------------------------------------------------------------------------ materials
void FldObject::set_priority(FLD_MAP_OBJ* obj, int priority) {
  for (Material* material : MaterialsOf(obj->model)) if (EffectiveQueue(material) == 3000) material->renderQueue = 3000 + priority;
}
void FldObject::set_priority2(FLD_MAP_OBJ* obj, int priority) {
  for (Material* material : MaterialsOf(obj->model)) material->renderQueue = priority;
}

std::vector<Material*> FldObject::get_material_list(const std::string& name) {
  std::vector<Material*> list;
  for (size_t i = 0; i < m_map_objs.size(); i++) {
    FLD_MAP_OBJ* o = m_map_objs[i].get();
    for (Material* material : MaterialsOf(o->model)) {
      size_t at = material->name.find(name);
      if (at != std::string::npos && at > 0) {                 // IndexOf(name) > 0
        list.push_back(material);
        material->shader = btst(o->flag, 134217728) ? s_shaderTransZ : s_shaderTrans;
      }
    }
  }
  return list;
}

void FldObject::save_org_color() {
  Color white = Color::white;
  if (!m_root_obj) return;
  std::vector<Renderer*> rs; m_root_obj->GetComponentsInChildren<Renderer>(rs);
  for (Renderer* renderer : rs)
    for (Material* material : renderer->materials()) { white.a = material->color.a; material->SetColor("_OrgColor", white); }
}

void FldObject::set_shader(Material* mtl) {
  Texture* tex = mtl->mainTexture;
  if (!tex) return;
  if (tex->name.find(".tim") != std::string::npos) {
    if (mtl->color.a != 1.f) {
      mtl->shader = s_shaderTrans;
    } else {
      Texture2D* t2 = dynamic_cast<Texture2D*>(tex);
      bool rgba32 = t2 ? (t2->origFormat == (int)TextureFormat::RGBA32) : false;
      if (!rgba32) { mtl->shader = s_shaderNormal; mtl->SetVector("_TexScale", 1.f, 1.f, 0.f, 0.f); }
      else mtl->shader = s_shaderAtest;
    }
  } else {
    mtl->shader = s_shaderTrans;
  }
}

void FldObject::init_model(Transform* model) {
  std::vector<Renderer*> rs; model->GetComponentsInChildren<Renderer>(rs);
  for (Renderer* renderer : rs) {
    for (Material* material : renderer->materials()) {
      if (material->mainTexture) {
        set_shader(material);
        SetSampler(material->mainTexture, FilterMode::Point, TextureWrapMode::Clamp, true);
      }
    }
  }
}

void FldObject::disable_game_object(Transform* obj, bool sw) {
  obj->gameObject->setActive(sw);
  for (Transform* item : obj->children()) disable_game_object(item, sw);
}

void FldObject::init_fld() {
  m_scale = Vector3::one;
  m_color = Color::white;
  disable_game_object(m_fld_model, false);
  m_root_obj = new GameObject();
  for (size_t i = 0; i < m_map_objs.size(); i++) {
    FLD_MAP_OBJ* o = m_map_objs[i].get();
    std::string text = D3(o->mdl_id);
    Transform* transform = m_fld_model;
    if (m_fld_model->GetChildCount() > 0) transform = (o->mdl_id >= 0 && o->mdl_id < m_fld_model->GetChildCount()) ? m_fld_model->GetChild(o->mdl_id) : nullptr;
    if (transform) {
      if (transform->GetChildCount() > 0) {
        // the shapes (children) are not cloned with every instance: detach them around the Instantiate
        std::vector<Transform*> array(transform->children());
        for (Transform* t2 : array) t2->SetParent(nullptr, false);
        o->model = Object::Instantiate(transform, o->pos, rotateXZY(o->rot));
        o->model->localScale = o->scl;
        o->model->SetParent(m_root_obj->transform);
        for (Transform* t2 : array) t2->SetParent(transform, false);
      } else {
        o->model = Object::Instantiate(transform, o->pos, rotateXZY(o->rot));
        o->model->localScale = o->scl;
        o->model->SetParent(m_root_obj->transform);
      }
      o->meshFilter = o->model->GetComponent<MeshFilter>();
      if (o->seq_obj_id != -1 || o->org_seq_id != -1) o->ucheck_seq = std::make_shared<UpdateChecker>();
      o->transbits = GetTransMaterialFlag(SharedMats(o->model));
      o->model->gameObject->setActive(true);
    } else {
      Debug::Log("model not found %s", text.c_str());
    }
  }
  if (m_has_plp && m_has_pam) {
    std::string text2 = "pam/";
    for (size_t j = 0; j < m_plp_data.size(); j++) {
      FLD_PLP_DATA& plp = m_plp_data[j];
      if (plp.pam_id < 0 || plp.pam_id >= (int)m_pam_data.size()) continue;
      FLD_PAM_DATA& pam = m_pam_data[plp.pam_id];
      for (size_t k = 0; k < pam.clut.size(); k++) {
        FLD_PAM& p = pam.clut[k];
        if (!p.texture) {
          std::string path = text2 + plp.pal_name + "." + D3((int)k);
          p.texture = Resources::Load<Texture>(path);
          if (p.texture) SetSampler(p.texture, FilterMode::Point, TextureWrapMode::Clamp, true);
          else Debug::Log("pam texture not found %s", path.c_str());
        }
      }
    }
  }
  if (m_sra_mot) for (size_t l = 0; l < m_sra_mot->size(); l++) (*m_sra_mot)[l]->mtl_list = get_material_list((*m_sra_mot)[l]->mtl_name);
  for (size_t i = 0; i < m_map_objs.size(); i++) {
    FLD_MAP_OBJ* o = m_map_objs[i].get();
    if (!o->model) continue;
    set_priority(o, o->priority);
  }
  save_org_color();
  init_seq();
  if (m_has_canim) {
    for (FLD_COMMON_ANIM_TBL& tbl : m_canim) {
      for (FLD_COMMON_ANIM_DATA& cad : tbl.data) {
        if (cad.mdl_id == -1) continue;
        std::shared_ptr<FLD_MESH_VTX> vtx;
        for (auto& op : m_map_objs) {
          FLD_MAP_OBJ* o3 = op.get();
          if (cad.mdl_id == o3->mdl_id) { vtx = o3->cur_seq; break; }
          if (cad.mdl_id == o3->org_mdl_id) { vtx = o3->org_seq; break; }
        }
        if (!vtx) {
          for (FLD_COMMON_ANIM_TBL& tbl2 : m_canim) {
            for (FLD_COMMON_ANIM_DATA& cad2 : tbl2.data) {
              if (&cad != &cad2 && cad.mdl_id == cad2.mdl_id) { vtx = cad2.seq; break; }       // (C#: no outer break either)
            }
          }
        }
        if (!vtx && m_fld_model && cad.mdl_id >= 0 && cad.mdl_id < m_fld_model->GetChildCount()) vtx = NewMeshVtx(m_fld_model->GetChild(cad.mdl_id), cad.flag << 18);
        cad.seq = vtx;
      }
    }
  }
  for (auto& op : m_map_objs) {
    FLD_MAP_OBJ* o4 = op.get();
    if (o4->a_matNoBit[0] == 0 && o4->a_matNoBit[1] == 0) continue;
    int num9 = 0;
    int renderQueue = 3000 + o4->a_priority;
    for (Material* material : SharedMats(o4->model)) {
      if ((o4->a_matNoBit[num9 >> 5] & (1 << num9)) != 0) {         // (C#: num9 is never incremented: only material 0 can match)
        material->shader = s_shaderTrans;
        material->renderQueue = renderQueue;
      }
    }
  }
  if (m_fld_model) { Object::Destroy(m_fld_model->gameObject); m_fld_model = nullptr; }
  m_update_color_flag = true;
}

void FldObject::ReplaseShader(FLD_MAP_OBJ* obj, Shader* src, Shader* dst) {
  if (!obj || !obj->model) return;
  for (Material* material : MaterialsOf(obj->model)) if (material->shader == src) material->shader = dst;
}

void FldObject::FixProblem(int mapId) { (void)mapId; }                   // DQ6: empty (the per-map fixes of DQ5 are gone; 707-709 moved to FixSlotPosition)

void FldObject::FixSlotPosition() {
  Camera* cam = Camera::main();
  if (m_root_obj && cam) m_root_obj->transform->Translate(0.f, -10.24f * (Layout::Aspect(cam->aspect()) - 0.5625f), 0.f);
}

void FldObject::MoveToEventCameraFirstKey(int frame, int end_frame, bool back) {
  int num = 0;
  if (!m_emv_mot || num < 0 || num >= (int)m_emv_mot->size()) return;
  FLD_MOTION* mot = (*m_emv_mot)[num].get();
  if (!mot->key || mot->key->empty()) return;
  FLD_EMV_KEY* k = static_cast<FLD_EMV_KEY*>((*mot->key)[0].get());
  Camera* cam = Camera::main();
  if (!cam) return;
  if (frame == 1) {
    Transform* transform = cam->transform();
    Vector3 key_tag = transform->position() + transform->rotation() * Vector3::forward * Vector3::Distance(k->pos, k->tag);
    m_key_pos = cam->transform()->position();
    m_key_tag = key_tag;
    if (end_frame == 1) {
      m_emv_back_frame = 0;
      m_org_pos = m_key_pos;
      m_org_tag = m_key_tag;
    }
  }
  float t = (float)frame / (float)end_frame;
  Vector3 position = Vector3::Lerp(m_key_pos, k->pos, t);
  Vector3 worldPosition = Vector3::Lerp(m_key_tag, k->tag, t);
  if (back) {
    position = Vector3::Lerp(m_key_pos, m_org_pos, t);
    worldPosition = Vector3::Lerp(m_key_tag, m_org_tag, t);
  }
  cam->transform()->setPosition(position);
  cam->transform()->LookAt(worldPosition, k->vec);
  m_billboard_flag = true;
}

void FldObject::Term() {
  if (GetCameraNo() > 0) SetCameraNo(0, 0);
  if (m_fld_model) { Object::Destroy(m_fld_model->gameObject); m_fld_model = nullptr; }
  if (m_root_obj) { Object::Destroy(m_root_obj); m_root_obj = nullptr; }
  for (auto& v : m_mesh_vtx_all) {
    if (v->mesh && Live(v->mesh)) Object::Destroy(v->mesh);
    for (Material* m : v->materials) if (m && Live(m)) Object::Destroy(m);
    v->mesh = nullptr; v->materials.clear();
  }
  m_mesh_vtx_all.clear();
  m_flags = 0;
  m_map_objs.clear(); m_obj_tbl.clear(); m_map = FLD_MAP();
  m_model_data.clear(); m_seq_data.clear(); m_has_seq_data = false; m_seq_obj.clear(); m_has_seq_obj = false;
  m_emv_mot.reset(); m_pmv_mot.reset(); m_sra_mot.reset();
  m_pam_data.clear(); m_has_pam = false; m_plp_data.clear(); m_has_plp = false; m_canim.clear(); m_has_canim = false; m_ean.clear(); m_has_ean = false;
  m_event_anim_id = 0;
}

// ------------------------------------------------------------------------------------------------ sequences (vertex animation) / keyframes
void FldObject::init_seq_one(int idx) {
  FLD_MAP_OBJ* o = m_map_objs[idx].get();
  if (o->seq_obj_id < 0 || o->seq_obj_id >= (int)m_seq_obj.size() || !o->model) return;
  FLD_SEQ_OBJ& so = m_seq_obj[o->seq_obj_id];
  if (so.seq_id < 0 || !btst(o->flag, 1879048192)) return;
  if (!m_fld_model) return;
  std::shared_ptr<FLD_MESH_VTX> vtx;
  for (auto& op : m_map_objs) {
    FLD_MAP_OBJ* o2 = op.get();
    if (o2 != o) {
      if (o->mdl_id == o2->mdl_id && o2->cur_seq) { vtx = o2->cur_seq; break; }
      if (o->mdl_id == o2->org_mdl_id && o2->org_seq) { vtx = o2->org_seq; break; }
    }
  }
  if (!vtx) {
    if (o->mdl_id < 0 || o->mdl_id >= m_fld_model->GetChildCount()) return;
    vtx = NewMeshVtx(m_fld_model->GetChild(o->mdl_id), o->flag);
  }
  o->cur_seq = vtx;
  vtx = nullptr;
  for (auto& op : m_map_objs) {
    FLD_MAP_OBJ* o3 = op.get();
    if (o3 != o) {
      if (o->org_mdl_id == o3->mdl_id && o3->cur_seq) { vtx = o3->cur_seq; break; }
      if (o->org_mdl_id == o3->org_mdl_id && o3->org_seq) { vtx = o3->org_seq; break; }
    }
  }
  if (!vtx) {
    if (o->org_mdl_id < 0 || o->org_mdl_id >= m_fld_model->GetChildCount()) return;
    vtx = NewMeshVtx(m_fld_model->GetChild(o->org_mdl_id), o->flag << 18);
  }
  o->org_seq = vtx;
  if (btst(o->flag, 1879048192) && o->meshFilter) o->meshFilter->mesh()->MarkDynamic();
}
void FldObject::init_seq() {
  if (m_has_seq_obj) for (int i = 0; i < m_map.mobj && i < (int)m_map_objs.size(); i++) init_seq_one(i);
}

int FldObject::fld_motion_update(FLD_MOTION* mot, FLD_MAP_OBJ* obj) {
  int result = -1;
  std::shared_ptr<KeyArray> keyp = mot->key;
  if (btst(mot->flag, 4) && obj && obj->m_motion) keyp = obj->m_motion->key;
  if (!keyp) return result;
  KeyArray& key = *keyp;
  if (mot->nkey != 0 && mot->_repeat_num != 0 && (int)key.size() >= mot->nkey) {
    auto call = [&](FLD_KEY* k1, FLD_KEY* k2, float t) -> int { return mot->updater ? mot->updater(k1, k2, t, obj, mot) : 0; };
    if (mot->start_delay > 0) {
      result = call(key[0].get(), key[0].get(), 0.f);
      mot->start_delay -= (int16_t)s_seq_frame_rate_step;
    } else {
      FLD_KEY* k1; FLD_KEY* k2;
      if (mot->cur_frame == mot->end_frame) {
        k1 = k2 = key[mot->nkey - 1].get();
      } else {
        int num = 0, num2 = mot->nkey;
        while (num < num2) {
          int num3 = (num + num2) >> 1;
          if (key[num3]->frame < mot->cur_frame) num = num3 + 1; else num2 = num3;
        }
        if (num >= mot->nkey) num = mot->nkey - 1;               // (C#: IndexOutOfRange)
        k1 = k2 = key[num].get();
        if (k1->frame > mot->cur_frame) k1 = key[num > 0 ? num - 1 : 0].get();
        else if (k1->frame < mot->cur_frame) k2 = key[num + 1 < mot->nkey ? num + 1 : num].get();
      }
      float num4;
      if (k1 == k2) {
        num4 = 0.f;
      } else {
        num4 = (float)(mot->cur_frame - k1->frame) / (float)(k2->frame - k1->frame);
        if (num4 == 1.f) { num4 = 0.f; k1 = k2; }
        else if (num4 == 0.f) { k2 = k1; }
      }
      result = call(k1, k2, num4);
      if (!btst(mot->flag, 2)) mot->cur_frame += s_seq_frame_rate_step;
      if (mot->cur_frame > mot->end_frame) {
        if (mot->repeat_num > 0) mot->repeat_num--;
        if (mot->repeat_num == 0) mot->cur_frame = mot->end_frame;
        else mot->cur_frame -= mot->end_frame;
        mot->start_delay = mot->repeat_delay;
      }
    }
  }
  return result;
}

int FldObject::emv_func(FLD_KEY* _k1, FLD_KEY* _k2, float t) {
  FLD_EMV_KEY* a = static_cast<FLD_EMV_KEY*>(_k1); FLD_EMV_KEY* b = static_cast<FLD_EMV_KEY*>(_k2);
  int idx = s_camera_idx;
  SetCameraPos(Vector3::Lerp(a->pos, b->pos, t), idx);
  SetCameraCent(Vector3::Lerp(a->tag, b->tag, t), idx);
  SetCameraUp(Vector3::Lerp(a->vec, b->vec, t), idx);
  return 0;
}

void FldObject::seq_build_mesh(FLD_KEY* _k1, FLD_KEY* _k2, float t, FLD_MAP_OBJ* obj) {
  FLD_SEQ_KEY* fLD_SEQ_KEY = static_cast<FLD_SEQ_KEY*>(_k1); FLD_SEQ_KEY* fLD_SEQ_KEY2 = static_cast<FLD_SEQ_KEY*>(_k2);
  if (!obj->meshFilter) return;
  Mesh* mesh = obj->meshFilter->mesh();
  FLD_MESH_VTX* cur_seq = obj->cur_seq.get();
  if (!mesh || cur_seq == nullptr || cur_seq->vtxs.empty()) return;
  int nvtx = (int)cur_seq->vtxs.size();
  if (fLD_SEQ_KEY->shape_id < 0 || fLD_SEQ_KEY->shape_id >= nvtx || fLD_SEQ_KEY2->shape_id < 0 || fLD_SEQ_KEY2->shape_id >= nvtx) return;     // (C#: IndexOutOfRange)
  if (fLD_SEQ_KEY == fLD_SEQ_KEY2 || fLD_SEQ_KEY->shape_id == fLD_SEQ_KEY2->shape_id || t <= 0.f || t >= 1.f) {
    FLD_VTX_DATA* d = cur_seq->vtxs[(!(t <= 0.f)) ? fLD_SEQ_KEY2->shape_id : fLD_SEQ_KEY->shape_id].get();
    if (!d->has_vertices || mesh->vertexCount() == (int)d->vertices.size()) {
      if (btst(obj->flag, 536870912)) mesh->vertices = d->vertices;
      if (btst(obj->flag, 1073741824)) mesh->uv = d->uv;
      if (btst(obj->flag, 268435456)) mesh->colors32 = d->colors32;
      mesh->SetDirty();
    }
    return;
  }
  size_t vertexCount = (size_t)mesh->vertexCount();
  FLD_VTX_DATA* d2 = cur_seq->vtxs[fLD_SEQ_KEY->shape_id].get();
  FLD_VTX_DATA* d3 = cur_seq->vtxs[fLD_SEQ_KEY2->shape_id].get();
  if ((d2->has_vertices && vertexCount != d2->vertices.size()) || (d3->has_vertices && vertexCount != d3->vertices.size())) return;
  if (btst(obj->flag, 536870912)) {
    if (!d2->has_vertices || !d3->has_vertices || mesh->vertices.size() < vertexCount) return;
    for (size_t i = 0; i < vertexCount; i++) mesh->vertices[i] = Vector3::Lerp(d2->vertices[i], d3->vertices[i], t);
  }
  if (btst(obj->flag, 1073741824)) {
    if (!d2->has_uv || !d3->has_uv) return;
    size_t n = std::min(mesh->uv.size(), std::min(d2->uv.size(), d3->uv.size()));
    for (size_t j = 0; j < n; j++) mesh->uv[j] = Vector2::Lerp(d2->uv[j], d3->uv[j], t);
  }
  if (btst(obj->flag, 268435456)) {
    if (!d2->has_colors32 || !d3->has_colors32) return;
    size_t n = std::min(mesh->colors32.size(), std::min(d2->colors32.size(), d3->colors32.size()));
    for (size_t k = 0; k < n; k++) mesh->colors32[k] = Color32Lerp(d2->colors32[k], d3->colors32[k], t);
  }
  mesh->SetDirty();
}

int FldObject::seq_func(FLD_KEY* k1, FLD_KEY* k2, float t, FLD_MAP_OBJ* obj) { seq_build_mesh(k1, k2, t, obj); return 0; }

int FldObject::seq_srt_func(FLD_KEY* _k1, FLD_KEY* _k2, float t, FLD_MAP_OBJ* obj) {
  FLD_SEQ_KEY_SRT* a = static_cast<FLD_SEQ_KEY_SRT*>(_k1); FLD_SEQ_KEY_SRT* b = static_cast<FLD_SEQ_KEY_SRT*>(_k2);
  if (!obj->model) return 0;
  obj->model->localPosition = obj->pos + Vector3::Lerp(a->pos, b->pos, t);
  obj->model->localScale = Vector3::Scale(obj->scl, Vector3::Lerp(a->scl, b->scl, t));
  obj->model->localRotation = rotateXZY(obj->rot + Vector3::Lerp(a->rot, b->rot, t));
  seq_build_mesh(a, b, t, obj);
  obj->dirty = 0;
  return 0;
}

int FldObject::sra_func(FLD_KEY* _k1, FLD_KEY* _k2, float t, FLD_MOTION* mot) {
  FLD_SRA_KEY* a = static_cast<FLD_SRA_KEY*>(_k1); FLD_SRA_KEY* b = static_cast<FLD_SRA_KEY*>(_k2);
  Color color = Color::Lerp(a->diffuse, b->diffuse, t);
  Color color2 = color * m_color;
  for (Material* material : mot->mtl_list) {
    if (!Live(material)) continue;
    if (material->mainTexture && !TexNameHas(material->mainTexture, "tz_")) { material->color = color2; material->SetColor("_OrgColor", color2); }
    else { material->color = color; material->SetColor("_OrgColor", color); }
  }
  m_update_color_flag = true;
  return 0;
}

int FldObject::pmv_func(FLD_KEY* _k1, FLD_KEY* _k2, float t, FLD_MAP_OBJ* obj) {
  FLD_PMV_KEY* a = static_cast<FLD_PMV_KEY*>(_k1); FLD_PMV_KEY* b = static_cast<FLD_PMV_KEY*>(_k2);
  if (!obj->model) return 0;
  obj->model->localPosition = obj->pos + Vector3::Lerp(a->pos, b->pos, t);
  obj->model->localScale = Vector3::Scale(obj->scl, Vector3::Lerp(a->scl, b->scl, t));
  obj->model->localRotation = rotateXZY(obj->rot + Vector3::Lerp(a->rot, b->rot, t));
  obj->dirty = 0;
  return 0;
}

int FldObject::c_pmv_func(FLD_KEY* _k1, FLD_KEY* _k2, float t, FLD_MAP_OBJ* obj) {
  FLD_PMV_KEY* a = static_cast<FLD_PMV_KEY*>(_k1); FLD_PMV_KEY* b = static_cast<FLD_PMV_KEY*>(_k2);
  if (!obj->model) return 0;
  Matrix4x4 m = Matrix4x4::TRS(obj->pos, rotateXZY(obj->rot), obj->scl);
  obj->model->localPosition = m.MultiplyPoint(Vector3::Lerp(a->pos, b->pos, t));
  obj->model->localScale = Vector3::Scale(obj->scl, Vector3::Lerp(a->scl, b->scl, t));
  obj->model->localRotation = rotateXZY(obj->rot + Vector3::Lerp(a->rot, b->rot, t));
  obj->dirty = 0;
  return 0;
}

void FldObject::update_pmv_one(int no) {
  if (no < 0 || no >= (int)m_map_objs.size() || no >= (int)m_obj_tbl.size()) return;
  FLD_MAP_OBJ* o = m_map_objs[no].get();
  if (m_obj_tbl[no] != -1 && !btst(o->flag, 16777216) && o->pmv_id >= 0 && m_pmv_mot && o->pmv_id < (int)m_pmv_mot->size()) {
    FLD_MOTION* mot = (*m_pmv_mot)[o->pmv_id].get();
    if (btst(mot->flag, 4)) { if (!o->m_motion) return; mot = o->m_motion.get(); }
    if (btst(o->flag, 4194304)) {
      bset(mot->flag, 2);
      fld_motion_update(mot, o);
      bclr(mot->flag, 2);
    } else {
      fld_motion_update(mot, o);
    }
  }
}

void FldObject::update_emv(int idx) {
  int num = m_camera_no[idx];
  if (!m_emv_mot || num == 0 || num > (int)m_emv_mot->size()) return;
  FLD_MOTION* mot = (*m_emv_mot)[num - 1].get();
  if (mot->cur_frame >= mot->end_frame) {
    if (m_emv_back_frame >= 0) {
      m_emv_back_frame++;
      if (m_emv_back_frame >= 23) MoveToEventCameraFirstKey(m_emv_back_frame - 22, 23, true);
      if (m_emv_back_frame >= 45) m_emv_back_frame = -1;
    }
  } else {
    s_camera_idx = idx;
    m_billboard_flag = true;
    fld_motion_update(mot, nullptr);
    Camera* cam = Camera::main();
    if (cam) {
      cam->transform()->setPosition(m_x32_camera_pos[0]);
      cam->transform()->LookAt(m_x32_camera_tag[0], m_x32_camera_vec[0]);
    }
  }
}

void FldObject::update_pmv() { if (m_pmv_mot) for (int i = 0; i < m_map.mobj; i++) update_pmv_one(i); }

void FldObject::update_seq_one(int idx) {
  if (idx < 0 || idx >= (int)m_map_objs.size() || idx >= (int)m_obj_tbl.size()) return;
  FLD_MAP_OBJ* o = m_map_objs[idx].get();
  if (o->seq_obj_id < 0 || o->seq_obj_id >= (int)m_seq_obj.size()) return;
  FLD_SEQ_OBJ& so = m_seq_obj[o->seq_obj_id];
  if (so.seq_id < 0 || m_obj_tbl[idx] == -1) return;
  if (so.seq_id >= (int)m_seq_data.size() || so.grp_id < 0 || so.grp_id >= (int)m_seq_data[so.seq_id]->grp.size()) return;
  FLD_MOTION* mot = m_seq_data[so.seq_id]->grp[so.grp_id].get();
  if (!mot->key || (int)mot->key->size() < mot->nkey || mot->nkey < 1) return;
  mot->start_delay = so.start_delay;
  mot->repeat_delay = so.repeat_delay;
  mot->repeat_num = so.repeat_num;
  mot->cur_frame = so.cur_frame;
  mot->_repeat_num = so._repeat_num;
  int nkey = mot->nkey;
  KeyArray& key = *mot->key;
  if (btst(mot->flag, 1)) {
    if (btst(mot->flag, 8)) {
      if (mot->nkey >= 2) {
        int frame = key[mot->nkey - 1]->frame;
        if (btst(o->flag, 2)) key[mot->nkey - 1] = key[0];       // NB: aliases key[0] (the C# does the same), so key[0].frame becomes `frame` too
        else key[mot->nkey - 1] = key[mot->nkey - 2];
        key[mot->nkey - 1]->frame = frame;
      }
    } else if (mot->nkey >= 2) {
      int shape_id = !btst(o->flag, 2) ? static_cast<FLD_SEQ_KEY*>(key[mot->nkey - 2].get())->shape_id : static_cast<FLD_SEQ_KEY*>(key[0].get())->shape_id;
      static_cast<FLD_SEQ_KEY*>(key[mot->nkey - 1].get())->shape_id = shape_id;
    }
  } else {
    mot->nkey--;
  }
  if (btst(o->flag, 4194304)) { bset(mot->flag, 2); fld_motion_update(mot, o); bclr(mot->flag, 2); }
  else fld_motion_update(mot, o);
  so.start_delay = mot->start_delay;
  so.repeat_delay = mot->repeat_delay;
  so.repeat_num = mot->repeat_num;
  so.cur_frame = (int16_t)mot->cur_frame;
  so._repeat_num = (int16_t)mot->_repeat_num;
  mot->nkey = (int16_t)nkey;
}
void FldObject::update_seq() { if (m_has_seq_obj) for (int i = 0; i < m_map.mobj; i++) update_seq_one(i); }

// ------------------------------------------------------------------------------------------------ palette animation (PAM / PLP) and material colour animation (SRA)
void FldObject::set_palette_data(FLD_PLP_DATA* plp, FLD_PAM_DATA* pam, int key) {
  if (plp->obj_id < 0 || plp->obj_id >= (int)m_map_objs.size()) return;
  FLD_MAP_OBJ* o = m_map_objs[plp->obj_id].get();
  if (key < 0 || key >= (int)pam->clut.size()) return;
  for (Material* material : MaterialsOf(o->model)) {
    if (material->mainTexture) {
      std::string text = material->mainTexture->name;
      size_t num = text.rfind('.');
      if (num != std::string::npos && num > 0) text = text.substr(0, num);
      if (text.find(plp->pal_name) != std::string::npos) material->mainTexture = pam->clut[key].texture;
    }
  }
}

void FldObject::update_plp() {
  if (!m_has_plp || !m_has_pam) return;
  for (size_t i = 0; i < m_plp_data.size(); i++) {
    FLD_PLP_DATA* plp = &m_plp_data[i];
    if (plp->pam_id < 0 || plp->pam_id >= (int)m_pam_data.size()) continue;
    FLD_PAM_DATA* pam = &m_pam_data[plp->pam_id];
    int key = pam->_cur_key;
    if (plp->event_id > 0) {
      if (plp->event_id == m_event_anim_id) continue;
      key = 0;
    }
    set_palette_data(plp, pam, key);
  }
  if (m_event_anim_id > 0) {
    for (size_t j = 0; j < m_plp_data.size(); j++) {
      FLD_PLP_DATA* plp = &m_plp_data[j];
      if (plp->event_id == m_event_anim_id && plp->pam_id >= 0 && plp->pam_id < (int)m_pam_data.size()) {
        FLD_PAM_DATA* pam = &m_pam_data[plp->pam_id];
        set_palette_data(plp, pam, pam->_cur_key);
      }
    }
  }
  for (size_t k = 0; k < m_pam_data.size(); k++) {
    FLD_PAM_DATA* pam = &m_pam_data[k];
    if (pam->_cur_key < 0 || pam->_cur_key >= (int)pam->clut.size()) continue;
    int16_t frame = pam->clut[pam->_cur_key].frame;
    pam->_cur_frame += (int16_t)s_seq_frame_rate_step;
    if (pam->_cur_frame >= frame) {
      pam->_cur_frame -= frame;
      pam->_cur_key++;
      if (pam->_cur_key >= pam->nclut) pam->_cur_key = 0;
    }
  }
  bset(m_flags, 128);
}

void FldObject::update_sra() {
  if (!m_sra_mot) return;
  for (size_t i = 0; i < m_sra_mot->size(); i++) {
    FLD_MOTION* mot = (*m_sra_mot)[i].get();
    if (mot->obj_id <= 0 || mot->obj_id == m_event_anim_id) fld_motion_update(mot, nullptr);
  }
}

void FldObject::update_material_color_force() { if (m_root_obj) update_material_color(); }

void FldObject::update_material_color() {
  for (auto& op : m_map_objs) {
    FLD_MAP_OBJ* o = op.get();
    if (!o->model) continue;
    int num = 0;
    const BitArray& transbits = o->transbits;
    float num2 = (float)o->alpha / 31.f;
    for (Material* material : SharedMats(o->model)) {
      if (!Live(material)) { num++; continue; }
      Color color = material->GetColor("_OrgColor");
      color.a *= num2;
      if (!(num < (int)transbits.size() && transbits[num])) color = color * m_color;
      num++;
      material->color = color;
    }
  }
}

void FldObject::obj_visible(FLD_MAP_OBJ* obj, bool sw) { if (obj->model && Live(obj->model->gameObject)) obj->model->gameObject->setActive(sw); }

// ------------------------------------------------------------------------------------------------ per-frame
void FldObject::Update() {
  Camera* main = Camera::main();
  if (!main || btst(m_flags, 4) || !m_root_obj) return;
  static int s_logged; if (s_logged < 3) { s_logged++; l_info("FldObject::Update #%d (cam no %d)", s_logged, m_camera_no[0]); }
  if (btst(m_flags, 2)) m_root_obj->transform->localScale = Vector3::zero;
  else m_root_obj->transform->localScale = m_scale;
  s_seq_frame_rate_step = 2;
  s_camera_idx = -1;
  update_emv(0);
  update_pmv();
  update_seq();
  for (size_t i = 0; i < m_map_objs.size() && i < m_obj_tbl.size(); i++) {
    FLD_MAP_OBJ* o = m_map_objs[i].get();
    if (!o->model) continue;
    obj_visible(o, m_obj_tbl[i] != -1);
    if (btst(o->flag, 33554432)) obj_visible(o, false);
    if (o->dirty != 0) fld_set_obj_matrix(o);
    if (btst(o->flag, 32)) {
      o->model->LookAt(main->transform()->position());
      o->model->Rotate(0.f, 180.f, 0.f);
    } else if (btst(o->flag, 4)) {
      o->model->localRotation = Quaternion::AngleAxis(main->transform()->eulerAngles().y, Vector3::up);
    }
  }
  if (m_update_color_flag) { update_material_color(); m_update_color_flag = false; }
  update_plp();
  update_sra();
}

// ------------------------------------------------------------------------------------------------ loading
std::shared_ptr<FldObject::MotionArray> FldObject::ReadMotion(ChunkFile& file, int n, KEY_TYPE key_type) {
  auto array = std::make_shared<MotionArray>();
  if (n < 0 || n > 100000) return array;
  std::vector<int> offs(n);
  for (int i = 0; i < n; i++) { offs[i] = file.ReadInt32(); array->push_back(std::make_shared<FLD_MOTION>()); }
  for (int j = 0; j < n; j++) {
    file.fseek(offs[j]);
    FLD_MOTION* m = (*array)[j].get();
    if (key_type == SRA) { m->mtl_name = file.getString(-1); file.skip(32); }
    m->flag = file.ReadInt16(); m->nkey = file.ReadInt16(); m->repeat_num = file.ReadInt16(); m->start_delay = file.ReadInt16(); m->repeat_delay = file.ReadInt16(); m->key_size = file.ReadInt16();
    m->cur_frame = file.ReadInt32(); m->end_frame = file.ReadInt32(); m->obj_id = file.ReadInt32(); m->_start_delay = file.ReadInt32(); m->_repeat_num = file.ReadInt32();
    int nkey = m->nkey < 0 ? 0 : m->nkey;
    m->key = std::make_shared<KeyArray>(nkey);
    KeyArray& keys = *m->key;
    switch (key_type) {
    case EMV:
      for (int k = 0; k < nkey; k++) { auto key = std::make_shared<FLD_EMV_KEY>(); key->frame = file.ReadInt32(); key->pos = file.readPosition(); key->tag = file.readPosition(); key->vec = file.readPosition(); keys[k] = key; }
      m->updater = [this](FLD_KEY* key1, FLD_KEY* key2, float time, FLD_MAP_OBJ*, FLD_MOTION*) -> int { return emv_func(key1, key2, time); };
      break;
    case PMV:
      for (int k = 0; k < nkey; k++) { auto key = std::make_shared<FLD_PMV_KEY>(); key->frame = file.ReadInt32(); key->pos = file.readPosition(); key->rot = file.readRotation(); key->scl = file.readVector3(); keys[k] = key; }
      if (btst(m->flag, 4))
        m->updater = [this](FLD_KEY* key1, FLD_KEY* key2, float time, FLD_MAP_OBJ* obj, FLD_MOTION*) -> int { return obj && obj->ucheck_pmv->check(key1, key2, time) ? c_pmv_func(key1, key2, time, obj) : 0; };
      else
        m->updater = [this](FLD_KEY* key1, FLD_KEY* key2, float time, FLD_MAP_OBJ* obj, FLD_MOTION*) -> int { return obj && obj->ucheck_pmv->check(key1, key2, time) ? pmv_func(key1, key2, time, obj) : 0; };
      break;
    case SEQ:
      if (btst(m->flag, 8)) {
        for (int k = 0; k < nkey; k++) { auto key = std::make_shared<FLD_SEQ_KEY_SRT>(); key->frame = file.ReadInt32(); key->shape_id = file.ReadInt32(); key->pos = file.readPosition(); key->rot = file.readRotation(); key->scl = file.readVector3(); keys[k] = key; }
        m->updater = [this](FLD_KEY* key1, FLD_KEY* key2, float time, FLD_MAP_OBJ* obj, FLD_MOTION*) -> int { return obj && obj->ucheck_seq && obj->ucheck_seq->check(key1, key2, time) ? seq_srt_func(key1, key2, time, obj) : 0; };
      } else {
        for (int k = 0; k < nkey; k++) { auto key = std::make_shared<FLD_SEQ_KEY>(); key->frame = file.ReadInt32(); key->shape_id = file.ReadInt32(); keys[k] = key; }
        m->updater = [this](FLD_KEY* key1, FLD_KEY* key2, float time, FLD_MAP_OBJ* obj, FLD_MOTION*) -> int { return obj && obj->ucheck_seq && obj->ucheck_seq->check(key1, key2, time) ? seq_func(key1, key2, time, obj) : 0; };
      }
      break;
    case SRA:
      for (int k = 0; k < nkey; k++) { auto key = std::make_shared<FLD_SRA_KEY>(); key->frame = file.ReadInt32(); key->amb = file.readColorf(); key->diffuse = file.readColorf(); key->spec = file.readColorf(); key->emissive = file.readColorf(); keys[k] = key; }
      m->ucheck = std::make_shared<UpdateChecker>();
      m->updater = [this](FLD_KEY* key1, FLD_KEY* key2, float time, FLD_MAP_OBJ*, FLD_MOTION* mm) -> int { return mm->ucheck->check(key1, key2, time) ? sra_func(key1, key2, time, mm) : 0; };
      break;
    default: break;
    }
  }
  return array;
}

void FldObject::SetBilinearFilter(bool sw) {
  FilterMode filterMode = sw ? FilterMode::Bilinear : FilterMode::Point;
  for (auto& op : m_map_objs)
    for (Material* material : MaterialsOf(op->model)) if (material->mainTexture) SetSampler(material->mainTexture, filterMode, TextureWrapMode::Clamp, false);
  if (!m_has_plp || !m_has_pam) return;
  for (size_t k = 0; k < m_plp_data.size(); k++) {
    FLD_PLP_DATA& plp = m_plp_data[k];
    if (plp.pam_id < 0 || plp.pam_id >= (int)m_pam_data.size()) continue;
    for (FLD_PAM& p : m_pam_data[plp.pam_id].clut) if (p.texture) SetSampler(p.texture, filterMode, TextureWrapMode::Clamp, false);
  }
}

bool FldObject::Load(const std::string& fname) {
  Term();
  m_data_path = fname;
  Transform* prefab = Resources::Load<Transform>(fname + ".fld");
  if (!prefab) { Debug::LogError("%s.fld not found", fname.c_str()); return false; }
  m_fld_model = Object::Instantiate(prefab);
  TextAsset* textAsset = Resources::Load<TextAsset>(fname + ".map");
  if (!textAsset) { Debug::LogError("%s not found", fname.c_str()); return false; }
  ChunkFile chunkFile(textAsset->bytes.data(), textAsset->bytes.size());
  while (chunkFile.nextChunk()) {
    std::string id = chunkFile.getIDString();
    if (id == "FMAP") {
      m_map = FLD_MAP();
      m_map.nobj = chunkFile.ReadInt32();
      m_map.mobj = chunkFile.ReadInt32();
      m_map.flag = chunkFile.ReadInt32();
      chunkFile.skip(8);
      m_map.merge_flg = chunkFile.ReadInt32() != 0;
      if (m_map.mobj < 0 || m_map.mobj > 100000) { Debug::LogError("FMAP: bad object count %d", m_map.mobj); m_map.mobj = 0; }
      m_map_objs.clear(); m_map_objs.reserve(m_map.mobj);
      for (int l = 0; l < m_map.mobj; l++) {
        auto o = std::make_shared<FLD_MAP_OBJ>();
        m_map_objs.push_back(o);
        o->pos = chunkFile.readPosition();
        o->id = chunkFile.ReadInt32();
        o->rot = chunkFile.readRotation();
        o->mdl_id = chunkFile.ReadInt16();
        o->common_id = chunkFile.ReadInt16();
        o->scl = chunkFile.readVector3();
        o->uid = chunkFile.ReadInt32();
        o->flag = chunkFile.ReadInt32();
        o->priority = chunkFile.ReadInt32();
        o->a_matNoBit[0] = chunkFile.ReadInt32();
        o->a_matNoBit[1] = chunkFile.ReadInt32();
        o->seq_obj_id = chunkFile.ReadInt16();
        o->pmv_id = chunkFile.ReadInt16();
        o->org_mdl_id = chunkFile.ReadInt16();
        o->org_seq_id = chunkFile.ReadInt16();
        o->org_pmv_id = chunkFile.ReadInt16();
        o->canim_id = chunkFile.ReadInt16();
        o->canim_no = chunkFile.ReadInt16();
        o->a_priority = chunkFile.ReadInt16();
        o->alpha = 31;
      }
      chunkFile.skip(4 * m_map.mobj);
      m_obj_tbl.assign(m_map.mobj, 0);
      for (int m = 0; m < m_map.mobj; m++) m_obj_tbl[m] = chunkFile.ReadInt16();
    } else if (id == "FMDL") {
      m_model_num = chunkFile.ReadInt32();
      chunkFile.skip(4);
      if (m_model_num < 0 || m_model_num > 100000) m_model_num = 0;
      m_model_data.assign(m_model_num, FLD_MDL_DATA());
      for (int i = 0; i < m_model_num; i++) {
        FLD_MDL_DATA& d = m_model_data[i];
        chunkFile.skip(12);
        d.flag = chunkFile.ReadInt32();
        chunkFile.skip(4);
        d.common_id = chunkFile.ReadInt32();
        int num7 = chunkFile.ReadInt32();
        d.name = chunkFile.getString(num7);
        chunkFile.skip(4);
        d.display_size = chunkFile.ReadInt32();
        d.shape_id1 = chunkFile.ReadInt32();
        d.shape_id2 = chunkFile.ReadInt32();
        d.time = chunkFile.ReadSingle();
      }
    } else if (id == "FETC") {
      m_etc = FLD_MAP_ETC();
      m_etc.bg_color = chunkFile.readColor();
      m_etc.fov = chunkFile.readFX32();
      m_etc.height = chunkFile.readFX32();
      m_etc.dist = chunkFile.readFX32();
      m_etc.limit_r = chunkFile.readFX32();
      m_etc.limit_l = chunkFile.readFX32();
      m_etc.limit_u = chunkFile.readFX32();
      m_etc.limit_d = chunkFile.readFX32();
    } else if (id == "FSEQ") {
      int num12 = chunkFile.ReadInt32();
      if (num12 < 0 || num12 > 100000) num12 = 0;
      m_seq_obj.assign(num12, FLD_SEQ_OBJ()); m_has_seq_obj = true;
      for (int i = 0; i < num12; i++) {
        FLD_SEQ_OBJ& s = m_seq_obj[i];
        s.obj_id = chunkFile.ReadInt16(); s.seq_id = chunkFile.ReadInt16(); s.grp_id = chunkFile.ReadInt16(); s.start_delay = chunkFile.ReadInt16();
        s.repeat_delay = chunkFile.ReadInt16(); s.repeat_num = chunkFile.ReadInt16(); s._start_delay = chunkFile.ReadInt16(); s._repeat_num = chunkFile.ReadInt16();
        s.cur_frame = chunkFile.ReadInt16();
        chunkFile.skip(2);
      }
    } else if (id == "FSQD") {
      auto d = std::make_shared<FLD_SEQ_DATA>();
      d->ngrp = chunkFile.ReadInt32();
      d->grp = *ReadMotion(chunkFile, d->ngrp, SEQ);
      m_seq_data.push_back(d); m_has_seq_data = true;
    } else if (id == "FPMV") {
      int n3 = chunkFile.ReadInt32();
      m_pmv_mot = ReadMotion(chunkFile, n3, PMV);
    } else if (id == "FEMV") {
      int n2 = chunkFile.ReadInt32();
      m_emv_mot = ReadMotion(chunkFile, n2, EMV);
    } else if (id == "FPAM") {
      int num8 = chunkFile.ReadInt32();
      if (num8 < 0 || num8 > 10000) num8 = 0;
      std::vector<int> array(num8);
      m_pam_data.assign(num8, FLD_PAM_DATA()); m_has_pam = true;
      for (int i = 0; i < num8; i++) array[i] = chunkFile.ReadInt32();
      for (int i = 0; i < num8; i++) {
        chunkFile.fseek(array[i]);
        FLD_PAM_DATA& p = m_pam_data[i];
        p._cur_frame = chunkFile.ReadInt16(); p._cur_key = chunkFile.ReadInt16(); p.nclut = chunkFile.ReadInt16(); p.flag = chunkFile.ReadInt16();
        p.clut.assign(p.nclut > 0 ? p.nclut : 0, FLD_PAM());
        for (int k = 0; k < (int)p.clut.size(); k++) {
          p.clut[k].frame = chunkFile.ReadInt16();
          if (btst(p.flag, 1)) chunkFile.skip(512); else chunkFile.skip(32);
        }
      }
    } else if (id == "FPLP") {
      int num4 = chunkFile.ReadInt32();
      if (num4 < 0 || num4 > 10000) num4 = 0;
      m_plp_data.assign(num4, FLD_PLP_DATA()); m_has_plp = true;
      for (int i = 0; i < num4; i++) {
        FLD_PLP_DATA& p = m_plp_data[i];
        p.pal_name = chunkFile.getString(-1);
        chunkFile.skip(16);
        p.pam_id = chunkFile.ReadByte();
        p.event_id = chunkFile.ReadByte();
        p.obj_id = chunkFile.ReadInt16();
        chunkFile.skip(4);
      }
    } else if (id == "FEAN") {
      int num2 = chunkFile.ReadInt32();
      chunkFile.skip(4);
      if (num2 < 0 || num2 > 100000) num2 = 0;
      m_ean.assign(num2, FLD_EVENT_ANIM_DATA()); m_has_ean = true;
      for (int i = 0; i < num2; i++) { m_ean[i].start = chunkFile.ReadInt16(); m_ean[i].end = chunkFile.ReadInt16(); }
    } else if (id == "FCAN") {
      int num = chunkFile.ReadInt32();
      if (num < 0 || num > 100000) num = 0;
      m_canim.assign(num, FLD_COMMON_ANIM_TBL()); m_has_canim = true;
      for (int i = 0; i < num; i++) { m_canim[i].ndata = chunkFile.ReadInt32(); chunkFile.skip(4); }
      for (int j = 0; j < num; j++) {
        FLD_COMMON_ANIM_TBL& t = m_canim[j];
        if (t.ndata < 0 || t.ndata > 10000) t.ndata = 0;
        t.data.assign(t.ndata, FLD_COMMON_ANIM_DATA());
        for (int k = 0; k < t.ndata; k++) {
          t.data[k].mdl_id = chunkFile.ReadInt16(); t.data[k].seq_obj_id = chunkFile.ReadInt16(); t.data[k].pmv_id = chunkFile.ReadInt16(); t.data[k].flag = chunkFile.ReadInt16();
        }
      }
    } else if (id == "FSRA") {
      int n = chunkFile.ReadInt32();
      m_sra_mot = ReadMotion(chunkFile, n, SRA);
    } else if (id == "FHDR" || id == "FLGT" || id == "FFOG" || id == "FPTX" || id == "FCRT" || id == "FCRS" || id == "FTEX" || id == "FTTL" || id == "FATB" || id == "FNAM") {
      // ignored chunks
    } else {
      Debug::LogError("ChunkError:%s", id.c_str());
    }
  }
  // Landscape only: the title flyover model (a finite ocean tile) ends inside a 960 px wide view and the right edge shows the black clear colour.
  // Behind the model use a sea blue instead (the model's own sea is lit a little lighter, so the horizon reads as ocean). Portrait is unchanged.
  { Color fill; if (Layout::Wide() && LandscapeFill(fname, &fill)) m_etc.bg_color = fill; }
  l_info("FldObject::Load %s: %d map objects, %d models, cameras %d, events %d", fname.c_str(), (int)m_map_objs.size(), m_model_num, GetCameraNoLength(), GetEventAnimationNum());
  init_fld();
#ifdef DQVI_HOST_DUMP
  for (size_t i = 0; i < m_map_objs.size(); i++) {
    FLD_MAP_OBJ* o = m_map_objs[i].get();
    MeshFilter* mf = o->model ? o->model->GetComponent<MeshFilter>() : nullptr;
    fprintf(stderr, "OBJ %zu uid %d cid %d mdl %d flag %08x prio %d a_prio %d matbits %x/%x tbl %d verts %d pos(%.1f %.1f %.1f) scl(%.2f %.2f %.2f) mats:", i, o->uid, o->common_id, o->mdl_id, o->flag, o->priority, o->a_priority, o->a_matNoBit[0], o->a_matNoBit[1], (int)m_obj_tbl[i],
            mf && mf->sharedMesh ? (int)mf->sharedMesh->vertices.size() : -1, o->pos.x, o->pos.y, o->pos.z, o->scl.x, o->scl.y, o->scl.z);
    for (Material* m : SharedMats(o->model)) fprintf(stderr, " [%s tex=%s(%dx%d wrap%d filt%d) col=%.2f,%.2f,%.2f,%.2f q=%d]", m->shader ? m->shader->name.c_str() : "?", m->mainTexture ? m->mainTexture->name.c_str() : "-", m->mainTexture ? m->mainTexture->width : 0, m->mainTexture ? m->mainTexture->height : 0, m->mainTexture ? (int)m->mainTexture->wrapMode : -1, m->mainTexture ? (int)m->mainTexture->filterMode : -1, m->color.r, m->color.g, m->color.b, m->color.a, m->renderQueue);
    fprintf(stderr, "\n");
    if (mf && mf->sharedMesh && i == 0) {
      Mesh* m = mf->sharedMesh; int dark = 0;
      for (auto& c : m->colors32) if (c.r < 8 && c.g < 8 && c.b < 8) dark++;
      fprintf(stderr, "MESH0 verts %zu colors32 %zu dark %d submeshes %d:", m->vertices.size(), m->colors32.size(), dark, m->subMeshCount());
      for (int k = 0; k < m->subMeshCount(); k++) { int d2 = 0; for (int idx : m->subTriangles[k]) if (idx < (int)m->colors32.size() && m->colors32[idx].r < 8 && m->colors32[idx].g < 8 && m->colors32[idx].b < 8) d2++; fprintf(stderr, " [%zu idx, %d dark]", m->subTriangles[k].size(), d2); }
      fprintf(stderr, "\n");
      for (int k = 0; k < m->subMeshCount(); k++) {
        double up = 0, dn = 0; auto& t = m->subTriangles[k];
        for (size_t q = 0; q + 2 < t.size(); q += 3) {
          Vector3 a = m->vertices[t[q]], b = m->vertices[t[q + 1]], c = m->vertices[t[q + 2]];
          double ny = (double)(b.z - a.z) * (c.x - a.x) - (double)(b.x - a.x) * (c.z - a.z);   // y of cross(b-a, c-a) (left-handed Unity: up = positive when CW seen from above)
          double ar = ny < 0 ? -ny : ny; if (ny > 0) up += ar; else dn += ar;
        }
        double sr = 0, sg = 0, sb = 0, sa = 0; int cn = 0; float py0 = 9e9f, py1 = -9e9f, ux0 = 9e9f, ux1 = -9e9f, uy0 = 9e9f, uy1 = -9e9f, px0 = 9e9f, px1 = -9e9f, pz0 = 9e9f, pz1 = -9e9f;
        for (int idx : t) { if (idx < (int)m->colors32.size()) { sr += m->colors32[idx].r; sg += m->colors32[idx].g; sb += m->colors32[idx].b; sa += m->colors32[idx].a; cn++; }
          if (idx < (int)m->uv.size()) { ux0 = std::min(ux0, m->uv[idx].x); ux1 = std::max(ux1, m->uv[idx].x); uy0 = std::min(uy0, m->uv[idx].y); uy1 = std::max(uy1, m->uv[idx].y); }
          py0 = std::min(py0, m->vertices[idx].y); py1 = std::max(py1, m->vertices[idx].y); px0 = std::min(px0, m->vertices[idx].x); px1 = std::max(px1, m->vertices[idx].x); pz0 = std::min(pz0, m->vertices[idx].z); pz1 = std::max(pz1, m->vertices[idx].z); }
        fprintf(stderr, "SUB %d area up %.1f dn %.1f avgcol %.0f %.0f %.0f %.0f uv[%.2f..%.2f, %.2f..%.2f] y[%.2f..%.2f] xz[%.1f..%.1f, %.1f..%.1f]\n", k, up, dn, cn ? sr / cn : 0, cn ? sg / cn : 0, cn ? sb / cn : 0, cn ? sa / cn : 0, ux0, ux1, uy0, uy1, py0, py1, px0, px1, pz0, pz1);
      }
    }
  }
  {   // XZ raster of every floor-facing triangle (y-up normal) of every object: '0'..'8' = submesh of object 0, '#' = other objects, '.' = nothing (void)
    const float X0 = -80.f, X1 = 80.f, Z0 = -80.f, Z1 = 80.f, CS = 1.0f; const int W = (int)((X1 - X0) / CS), H = (int)((Z1 - Z0) / CS);
    std::vector<char> grid((size_t)W * H, '.');
    for (size_t i = 0; i < m_map_objs.size(); i++) {
      FLD_MAP_OBJ* o = m_map_objs[i].get(); MeshFilter* mf = o->model ? o->model->GetComponent<MeshFilter>() : nullptr;
      if (!mf || !mf->sharedMesh) continue;
      Mesh* m = mf->sharedMesh;
      for (int k = 0; k < m->subMeshCount(); k++) {
        auto& t = m->subTriangles[k];
        for (size_t q = 0; q + 2 < t.size(); q += 3) {
          Vector3 v[3]; for (int e = 0; e < 3; e++) { Vector3 a = m->vertices[t[q + e]]; v[e] = Vector3(a.x * o->scl.x + o->pos.x, a.y * o->scl.y + o->pos.y, a.z * o->scl.z + o->pos.z); }
          double ny = (double)(v[1].z - v[0].z) * (v[2].x - v[0].x) - (double)(v[1].x - v[0].x) * (v[2].z - v[0].z);
          if (std::fabs(ny) < 1e-4) continue;
          float minx = std::min({v[0].x, v[1].x, v[2].x}), maxx = std::max({v[0].x, v[1].x, v[2].x}), minz = std::min({v[0].z, v[1].z, v[2].z}), maxz = std::max({v[0].z, v[1].z, v[2].z});
          for (int gz = std::max(0, (int)((minz - Z0) / CS)); gz <= std::min(H - 1, (int)((maxz - Z0) / CS)); gz++) for (int gx = std::max(0, (int)((minx - X0) / CS)); gx <= std::min(W - 1, (int)((maxx - X0) / CS)); gx++) {
            float px = X0 + (gx + 0.5f) * CS, pz = Z0 + (gz + 0.5f) * CS;
            auto edge = [&](const Vector3& a, const Vector3& b) { return (double)(b.x - a.x) * (pz - a.z) - (double)(b.z - a.z) * (px - a.x); };
            double e0 = edge(v[0], v[1]), e1 = edge(v[1], v[2]), e2 = edge(v[2], v[0]);
            if ((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0)) { char& c = grid[(size_t)gz * W + gx]; if (i == 0) c = (char)('0' + k); else if (c == '.') c = '#'; }
          }
        }
      }
    }
    fprintf(stderr, "RASTER x %.0f..%.0f z %.0f..%.0f cell %.1f (rows = z ascending, cols = x ascending)\n", X0, X1, Z0, Z1, CS);
    for (int gz = 0; gz < H; gz++) { std::string row(grid.begin() + (size_t)gz * W, grid.begin() + (size_t)(gz + 1) * W); fprintf(stderr, "R %s\n", row.c_str()); }
  }
#endif
  { int nseq = 0; for (auto& o : m_map_objs) if (o->cur_seq) nseq++; l_info("FldObject::Load %s: init done (%d vertex-animated objects, %d mesh sets)", fname.c_str(), nseq, (int)m_mesh_vtx_all.size()); }
  return true;
}

// Only the story scenes whose model is a diorama that the 4:3 camera never left. The native sends its own (black) back_color after the load (NativeManager::cmd_back_color), so that path asks too.
// e02din1: sea blue (the model's sea is lit a little lighter, so the horizon reads as ocean). e01din1 (prologue campfire): the canopy at the left edge renders (7,21,26) of 255.
// Not made generic: a "black -> edge colour" rule would also paint the void around interiors (c01uf1 courtyard, rooms), where black is the right answer.
bool FldObject::LandscapeFill(const std::string& fname, Color* out) {
  static const struct { const char* map; float r, g, b; } kFill[] = { { "e02din1", 0.10f, 0.30f, 0.58f }, { "e01din1", 7.f / 255.f, 21.f / 255.f, 26.f / 255.f } };
  for (auto& f : kFill) if (fname.find(f.map) != std::string::npos) { *out = Color(f.r, f.g, f.b, 1.f); return true; }
  return false;
}

void FldObject::ChangeMapTable(int16_t tbl_id, int16_t obj_id) {
  if (tbl_id >= 0 && tbl_id < (int)m_map_objs.size() && tbl_id < (int)m_obj_tbl.size()) m_obj_tbl[tbl_id] = obj_id;
}

void FldObject::fld_set_obj_matrix(FLD_MAP_OBJ* obj) {
  Transform* model = obj->model;
  if (!model) { obj->dirty = 0; return; }
  if ((obj->dirty & 8) != 0) obj->pos = model->position();
  else if ((obj->dirty & 1) != 0) model->localPosition = obj->pos;
  if ((obj->dirty & 0x10) != 0) obj->scl = model->localScale;
  else if ((obj->dirty & 2) != 0) model->localScale = obj->scl;
  if ((obj->dirty & 0x20) != 0) obj->rot = model->rotation().eulerAngles();
  else if ((obj->dirty & 4) != 0) model->localRotation = rotateXZY(obj->rot);
  obj->dirty = 0;
}

void FldObject::SetMaterialColor(Color color) { m_color = color; m_update_color_flag = true; }

void FldObject::SetVertexColor(Color color) {
  if (!m_root_obj) return;
  std::vector<MeshFilter*> fs; m_root_obj->GetComponentsInChildren<MeshFilter>(fs);
  for (MeshFilter* mf : fs) {
    Mesh* mesh = mf->mesh();
    if (!mesh) continue;
    for (Color& c : mesh->colors) c = color;
    for (Color32& c : mesh->colors32) c = Color32(color);
    mesh->SetDirty();
  }
}

void FldObject::calculateExecSepia() {
  for (auto& op : m_map_objs) {
    for (Material* material : MaterialsOf(op->model)) {
      if (!material->shader) continue;
      std::string name = material->shader->name;
      if (name.size() >= 6 && name.compare(name.size() - 6, 6, "_sepia") == 0) continue;     // already swapped (the C# would build "..._sepia_sepia")
      name += "_sepia";
      Shader* s = Shader::Find(name);
      if (s && s->id >= 0) material->shader = s;                                                // no sepia variant (e.g. fld_transz): keep the shader
    }
  }
  save_org_color();
}

void FldObject::SetRootVisible(bool sw) { if (m_root_obj) m_root_obj->SetActive(sw); }
