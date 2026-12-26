// OpenEmulation effect for Adobe Premiere. Thin wrapper: all picture work happens in oe_core.cpp.
// Adobe's headers only compile in this order
#include "AEConfig.h"
#include "entry.h"
#include "AEFX_SuiteHelper.h"
#include "PrSDKAESupport.h"
#include "AE_Effect.h"
#include "AE_EffectCB.h"
#include "AE_EffectCBSuites.h"
#include "AE_Macros.h"
#include "AEGP_SuiteHandler.h"
#include "String_Utils.h"
#include "Param_Utils.h"
#include "oe_controls.h"
#include <new>
#include <vector>

// Disk ids are fixed forever so saved projects keep working: only ever add new ones.
enum { ID_INPUT = 1, ID_OUTPUT, ID_LOOK, ID_STRENGTH, ID_COLOR, ID_EXPOSURE, ID_CONTRAST, ID_DEPTH, ID_PUNCH, ID_WARMTH, ID_TINT, ID_FADE, ID_RANGE, ID_COLOR_END,
       ID_FILM, ID_FORMAT, ID_HALATION, ID_BLOOM, ID_GRAIN, ID_FILM_END };

static const char* INPUTS = "Rec.709|SDR Rec.2020|Display P3|ACEScct|DaVinci Intermediate";
static const char* OUTPUTS = "Auto (follow input)|Rec.709|SDR Rec.2020|Display P3|ACEScct|DaVinci Intermediate";
static const int VERSION_NUMBER = PF_VERSION(0, 6, 0, PF_Stage_DEVELOP, 1);
static_assert(PF_VERSION(0, 6, 0, PF_Stage_DEVELOP, 1) == 196609, "keep in step with the PiPL");
static_assert(PF_OutFlag_NON_PARAM_VARY == 0x4 && PF_OutFlag2_SUPPORTS_THREADED_RENDERING == 0x8000000, "keep in step with the PiPL");

static PF_Err GlobalSetup(PF_InData* in_data, PF_OutData* out_data) {
  out_data->my_version = VERSION_NUMBER;
  out_data->out_flags = PF_OutFlag_NON_PARAM_VARY;  // grain changes every frame, also on stills
  out_data->out_flags2 = PF_OutFlag2_SUPPORTS_THREADED_RENDERING;
  if (in_data->appl_id == kAppID_Premiere) {
    AEFX_SuiteScoper<PF_PixelFormatSuite1> pf(in_data, kPFPixelFormatSuite, kPFPixelFormatSuiteVersion1, out_data);
    pf->ClearSupportedPixelFormats(in_data->effect_ref);
    pf->AddSupportedPixelFormat(in_data->effect_ref, PrPixelFormat_BGRA_4444_32f);
  }
  return PF_Err_NONE;
}

static PF_Err ParamsSetup(PF_InData* in_data, PF_OutData* out_data) {
  PF_ParamDef def;
#define OE_SLIDER(name, lo, hi, dflt, prec, id) PF_ADD_FLOAT_SLIDERX(name, lo, hi, lo, hi, dflt, prec, PF_ValueDisplayFlag_NONE, 0, id)
  PF_ADD_POPUPX("Input", OE_INPUTS, 1, INPUTS, 0, ID_INPUT);
  PF_ADD_POPUPX("Output", 6, 1, OUTPUTS, 0, ID_OUTPUT);
  PF_ADD_POPUPX("Look", oeLookCount(), 2, oeLookNames(), 0, ID_LOOK);
  OE_SLIDER("Look strength", 0, 100, 100, PF_Precision_INTEGER, ID_STRENGTH);
  PF_ADD_TOPICX("Color", 0, ID_COLOR);
  OE_SLIDER("Exposure", -4, 4, 0, PF_Precision_HUNDREDTHS, ID_EXPOSURE);
  OE_SLIDER("Contrast", 50, 160, 100, PF_Precision_INTEGER, ID_CONTRAST);
  OE_SLIDER("Color depth", 0, 200, 100, PF_Precision_INTEGER, ID_DEPTH);
  OE_SLIDER("Primary punch", 0, 100, 70, PF_Precision_INTEGER, ID_PUNCH);
  OE_SLIDER("Warmth", -100, 100, 0, PF_Precision_INTEGER, ID_WARMTH);
  OE_SLIDER("Tint", -100, 100, 0, PF_Precision_INTEGER, ID_TINT);
  OE_SLIDER("Fade", 0, 100, 0, PF_Precision_INTEGER, ID_FADE);
  OE_SLIDER("Flat footage range", 50, 250, 100, PF_Precision_INTEGER, ID_RANGE);
  AEFX_CLR_STRUCT(def);
  PF_END_TOPIC(ID_COLOR_END);
  PF_ADD_TOPICX("Film", 0, ID_FILM);
  PF_ADD_POPUPX("Film format", 4, 3, "Super 8|16mm|35mm|65mm", 0, ID_FORMAT);
  OE_SLIDER("Halation", 0, 100, 20, PF_Precision_INTEGER, ID_HALATION);
  OE_SLIDER("Bloom", 0, 100, 0, PF_Precision_INTEGER, ID_BLOOM);
  OE_SLIDER("Grain", 0, 150, 35, PF_Precision_INTEGER, ID_GRAIN);
  AEFX_CLR_STRUCT(def);
  PF_END_TOPIC(ID_FILM_END);
  out_data->num_params = P_COUNT;
  return PF_Err_NONE;
}

static OeParams readParams(PF_InData* in, PF_ParamDef* p[]) {
  double v[P_COUNT] = {};
  for (int i = 1; i < P_COUNT; i++) if (!oeIsGroup(i)) v[i] = oeIsMenu(i) ? p[i]->u.pd.value - 1 : p[i]->u.fs_d.value;  // menus count from 1 here
  return oeFromControls(v, in->time_step ? (int)(in->current_time / in->time_step) : (int)in->current_time);
}

static PF_Err Render(PF_InData* in_data, PF_OutData* out_data, PF_ParamDef* params[], PF_LayerDef* output) {
  const PF_LayerDef& src = params[P_LAYER]->u.ld;
  const int w = src.width < output->width ? src.width : output->width, h = src.height < output->height ? src.height : output->height;
  if (w < 1 || h < 1 || !src.data || !output->data) return PF_Err_NONE;
  const OeParams o = readParams(in_data, params);
  if (in_data->appl_id == kAppID_Premiere) {
    AEFX_SuiteScoper<PF_PixelFormatSuite1> pf(in_data, kPFPixelFormatSuite, kPFPixelFormatSuiteVersion1, out_data);
    PrPixelFormat format = PrPixelFormat_Invalid;
    pf->GetPixelFormat(output, &format);
    if (format == PrPixelFormat_BGRA_4444_32f) { oeRender(src.data, src.rowbytes, output->data, output->rowbytes, w, h, o); return PF_Err_NONE; }
    if (format != PrPixelFormat_ARGB_4444_8u) return PF_Err_UNRECOGNIZED_PARAM_TYPE;
  }
  // 8-bit ARGB: the format every host can fall back to
  std::vector<float> a((size_t)w * h * 4);
  for (int y = 0; y < h; y++) {
    auto s = (const PF_Pixel8*)((const char*)src.data + (ptrdiff_t)src.rowbytes * y); float* d = &a[(size_t)y * w * 4];
    for (int x = 0; x < w; x++, d += 4) { d[0] = s[x].blue / 255.0f; d[1] = s[x].green / 255.0f; d[2] = s[x].red / 255.0f; d[3] = s[x].alpha / 255.0f; }
  }
  oeRender(a.data(), w * 16LL, a.data(), w * 16LL, w, h, o);
  auto to8 = [](float v) { return (A_u_char)(v <= 0 ? 0 : v >= 1 ? 255 : v * 255.0f + 0.5f); };
  for (int y = 0; y < h; y++) {
    auto d = (PF_Pixel8*)((char*)output->data + (ptrdiff_t)output->rowbytes * y); const float* s = &a[(size_t)y * w * 4];
    for (int x = 0; x < w; x++, s += 4) { d[x].blue = to8(s[0]); d[x].green = to8(s[1]); d[x].red = to8(s[2]); d[x].alpha = to8(s[3]); }
  }
  return PF_Err_NONE;
}

extern "C" DllExport PF_Err PluginDataEntryFunction2(PF_PluginDataPtr inPtr, PF_PluginDataCB2 inPluginDataCallBackPtr, SPBasicSuite*, const char*, const char*) {
  PF_Err result = PF_Err_INVALID_CALLBACK;
  result = PF_REGISTER_EFFECT_EXT2(inPtr, inPluginDataCallBackPtr, "OpenEmulation", "OpenEmulsion Film", "OpenEmulation", AE_RESERVED_INFO, "EffectMain", "");
  return result;
}

extern "C" DllExport PF_Err EffectMain(PF_Cmd cmd, PF_InData* in_data, PF_OutData* out_data, PF_ParamDef* params[], PF_LayerDef* output, void*) {
  try {
    switch (cmd) {
      case PF_Cmd_ABOUT: PF_SPRINTF(out_data->return_msg, "OpenEmulation 0.6\rFree, open source film emulation (MIT)."); break;
      case PF_Cmd_GLOBAL_SETUP: return GlobalSetup(in_data, out_data);
      case PF_Cmd_PARAMS_SETUP: return ParamsSetup(in_data, out_data);
      case PF_Cmd_RENDER: return Render(in_data, out_data, params, output);
      default: break;
    }
  } catch (PF_Err& e) { return e; }
  catch (const std::bad_alloc&) { return PF_Err_OUT_OF_MEMORY; }
  catch (...) { return PF_Err_INTERNAL_STRUCT_DAMAGED; }  // never let an exception reach the host
  return PF_Err_NONE;
}
