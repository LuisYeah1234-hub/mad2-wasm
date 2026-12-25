// mad2 - ReXGlue Recompiled Project

#include "generated/default/mad2_init.h"

#include "mad2_app.h"

#ifdef __EMSCRIPTEN__
extern "C" void __wrap___imp__XGetGameRegion(PPCContext& ctx, uint8_t* base) {
    ctx.r3.u64 = 0x0201; // Force Europe PAL everywhere!
}
#elif defined(_WIN32)
extern "C" void __imp__XGetGameRegion(PPCContext& ctx, uint8_t* base) {
    ctx.r3.u64 = 0x0201; // Force Europe PAL everywhere!
}
#endif

void MidAsm_PatchLocalizedObject(PPCRegister& r3, PPCRegister& r27) {
  uint32_t ptr = r27.u32;
  if (ptr == 0) return;

  auto* ts = rex::runtime::ThreadState::Get();
  if (!ts || !ts->memory()) return;
  auto* mem = ts->memory();

  auto write_object_ptr = [&](uint32_t new_ptr) {
    r27.u32 = new_ptr;
    if (r3.u32 != 0) {
      uint32_t be_ptr = ((new_ptr >> 24) & 0xFF) |
                        ((new_ptr >> 8) & 0xFF00) |
                        ((new_ptr << 8) & 0xFF0000) |
                        ((new_ptr << 24) & 0xFF000000);
      *mem->TranslateVirtual<uint32_t*>(r3.u32 + 32) = be_ptr;
    }
  };

  static std::mutex s_mutex;
  static std::unordered_map<uint32_t, uint32_t> s_cache;
  {
    std::lock_guard lock(s_mutex);
    auto it = s_cache.find(ptr);
    if (it != s_cache.end()) {
      if (it->second != ptr) {
        write_object_ptr(it->second);
      }
      return;
    }
  }

  auto load_be16 = [&](uint32_t a) -> uint16_t {
    uint16_t v = *mem->TranslateVirtual<uint16_t*>(a);
    return static_cast<uint16_t>((v >> 8) | (v << 8));
  };
  auto store_be16 = [&](uint32_t a, uint16_t v) {
    *mem->TranslateVirtual<uint16_t*>(a) = static_cast<uint16_t>((v >> 8) | (v << 8));
  };

  // Empty replacement removes "Xbox 360" completely (or change to u"Browser" / u"Web")
  static const char16_t kReplacement[] = u"";
  constexpr int kReplLen = (sizeof(kReplacement) / sizeof(char16_t)) - 1;

  auto is_xbox360 = [&](uint32_t a) -> bool {
    uint16_t c0 = load_be16(a);
    if (c0 != u'X' && c0 != u'x') return false;
    uint16_t c1 = load_be16(a + 2);
    uint16_t c2 = load_be16(a + 4);
    uint16_t c3 = load_be16(a + 6);
    uint16_t c4 = load_be16(a + 8);
    return (c1 == u'b' || c1 == u'B') &&
           (c2 == u'o' || c2 == u'O') &&
           (c3 == u'x' || c3 == u'X') &&
           (c4 == u' ' || c4 == 0x00A0) &&
           load_be16(a + 10) == u'3' &&
           load_be16(a + 12) == u'6' &&
           load_be16(a + 14) == u'0';
  };

  bool found = false;
  for (int i = 0; i < 512; ++i) {
    uint32_t addr = ptr + i * 2;
    if (load_be16(addr) == 0) break;
    if (is_xbox360(addr)) {
      found = true;
      break;
    }
  }

  bool is_stack = (ptr >= 0x70000000 && ptr < 0x80000000);
  if (!found) {
    if (!is_stack) {
      std::lock_guard lock(s_mutex);
      s_cache[ptr] = ptr;
    }
    return;
  }

  static uint32_t s_ring_base = 0;
  static int s_ring_slot = 0;

  uint32_t dst_base = 0;
  {
    std::lock_guard lock(s_mutex);
    if (is_stack) {
      if (s_ring_base == 0) {
        s_ring_base = mem->SystemHeapAlloc(16 * 2048);
      }
      dst_base = s_ring_base + (s_ring_slot * 2048);
      s_ring_slot = (s_ring_slot + 1) & 15;
    } else {
      dst_base = mem->SystemHeapAlloc(2048);
    }
  }

  int src_idx = 0, dst_idx = 0;
  while (src_idx < 512 && dst_idx < 900) {
    uint32_t s_addr = ptr + src_idx * 2;
    uint16_t c0 = load_be16(s_addr);
    if (c0 == 0) break;
    if (is_xbox360(s_addr)) {
      for (int r = 0; r < kReplLen; ++r) {
        store_be16(dst_base + dst_idx * 2, static_cast<uint16_t>(kReplacement[r]));
        ++dst_idx;
      }
      src_idx += 8;
      // Collapse double space left behind when kReplacement is empty
      if (kReplLen == 0 && dst_idx > 0 && load_be16(dst_base + (dst_idx - 1) * 2) == u' ' &&
          load_be16(ptr + src_idx * 2) == u' ') {
        ++src_idx;
      }
    } else {
      store_be16(dst_base + dst_idx * 2, c0);
      ++dst_idx;
      ++src_idx;
    }
  }
  // Trim trailing space if "Xbox 360" was at the end of a phrase
  if (kReplLen == 0 && dst_idx > 0 && load_be16(dst_base + (dst_idx - 1) * 2) == u' ') {
    --dst_idx;
  }
  store_be16(dst_base + dst_idx * 2, 0);

  if (!is_stack) {
    std::lock_guard lock(s_mutex);
    s_cache[ptr] = dst_base;
  }
  write_object_ptr(dst_base);
}

// Required for multiplayer: ReXGlue only reports player 1 as signed in, causing the game
// to softlock all inputs while waiting for additional players to sign in to Xbox Live.
uint32_t XamUserGetSigninState_hook(uint32_t user_index) {
    (void)user_index;
    return true; // eXUserSigninState_SignedInLocally
}
REX_HOOK(__imp__XamUserGetSigninState, XamUserGetSigninState_hook)

REX_DEFINE_APP(mad2, mad2App::Create)
