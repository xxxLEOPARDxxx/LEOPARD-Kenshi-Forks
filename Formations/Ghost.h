// GHOST OUTLINES - while the drag is held, one square per valid slot on the
// chosen surface.
//
// Each slot is laid out by Layout(), projected onto the selected surface,
// moved into Ogre's floating-origin space (world minus the shift the
// cast uses), and projected with the game's own cast camera:
//   clip = Frustum::getProjectionMatrix() * Camera::getViewMatrix(true) * p
// which is exactly the pair getCameraToViewportRay inverts, so a marker and a
// cast through the same pixel agree. Ogre::Matrix4 is sixteen floats, row
// major, column-vector convention (x' = m00 x + m01 y + m02 z + m03).
//
// A marker is a MyGUI "Widget" wearing "WhiteSkin" on the "Back" layer (the
// lowest shared layer, under every window), tinted with Widget::setColour.
// Widgets are created once, on the game thread, and hidden between drags.
// Everything is resolved by name; nothing is walked.
typedef const float* (*CAM_viewMat_t)(void* cam, bool ownFrustumOnly);
typedef const float* (*FR_projMat_t)(void* frustum);
typedef void* (*GuiGetPtr_t)();
typedef void* (*GuiCreate_t)(void* self, const void* type, const void* skin, int x, int y, int w, int h, int align, const void* layer, const void* name);
typedef void  (*W_setPos_t)(void* w, int x, int y);
typedef void  (*W_setVisible_t)(void* w, bool v);
typedef void  (*W_setAlpha_t)(void* w, float a);
struct MgColour { float r, g, b, a; };
typedef void  (*W_setColour_t)(void* w, const MgColour* c);
static CAM_viewMat_t  CAM_getViewMatrix = 0;
static FR_projMat_t   FR_getProjectionMatrix = 0;
static GuiGetPtr_t    MG_getGui = 0;
static GuiCreate_t    MG_guiCreate = 0;
static W_setPos_t     MG_setPosition = 0;
static W_setVisible_t MG_setVisible = 0;
static W_setAlpha_t   MG_setAlpha = 0;
static W_setColour_t  MG_setColour = 0;
struct OverlayWidget { void* widget; int x, y; bool visible; };
static OverlayWidget g_ghost[SQUAD_MAX] = {};
static int   g_ghostSpan = 0;
static int   g_ghostShown = 0;
static void FlagUnlink(void* widget);

struct OverlayLifetime
{
    virtual ~OverlayLifetime() {}
    virtual void unlink(void* widget)
    {
        manager = nullptr;
        for (int i = 0; i < g_ghostSpan; ++i)
            if (g_ghost[i].widget == widget) { g_ghost[i] = {}; break; }
        FlagUnlink(widget);
    }
    void* manager = nullptr;
};
static OverlayLifetime g_overlayLifetime;
static GuiGetPtr_t MG_getWidgetManager = nullptr;
static void (*MG_registerUnlinker)(void*, void*) = nullptr;
static void (*MG_destroyWidget)(void*, void*) = nullptr;
static void (*MG_setWidgetProperty)(void*, const EngineString*, const EngineString*) = nullptr;
static bool  g_ghostDead = false;             // creation faulted or returned null: never again this session
static const int GHOST_SIZE = 10;
static const int ALIGN_DEFAULT = 5;           // MyGUI::Align Left|Top; a one-int struct, passed as an int

static void GhostInit(HMODULE mygui, HMODULE ogre)
{
    if (ogre)
    {
        CAM_getViewMatrix = (CAM_viewMat_t)GetProcAddress(ogre, "?getViewMatrix@Camera@Ogre@@QEBAAEBVMatrix4@2@_N@Z");
        FR_getProjectionMatrix = (FR_projMat_t)GetProcAddress(ogre, "?getProjectionMatrix@Frustum@Ogre@@UEBAAEBVMatrix4@2@XZ");
    }
    if (mygui)
    {
        MG_getWidgetManager = (GuiGetPtr_t)GetProcAddress(mygui, "?getInstancePtr@?$Singleton@VWidgetManager@MyGUI@@@MyGUI@@SAPEAVWidgetManager@2@XZ");
        MG_registerUnlinker = (decltype(MG_registerUnlinker))GetProcAddress(mygui, "?registerUnlinker@WidgetManager@MyGUI@@QEAAXPEAVIUnlinkWidget@2@@Z");
        MG_destroyWidget = (decltype(MG_destroyWidget))GetProcAddress(mygui, "?destroyWidget@Gui@MyGUI@@QEAAXPEAVWidget@2@@Z");
        MG_setWidgetProperty = (decltype(MG_setWidgetProperty))GetProcAddress(mygui, "?setProperty@Widget@MyGUI@@QEAAXAEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0@Z");
        MG_getGui = (GuiGetPtr_t)GetProcAddress(mygui, "?getInstancePtr@?$Singleton@VGui@MyGUI@@@MyGUI@@SAPEAVGui@2@XZ");
        MG_guiCreate = (GuiCreate_t)GetProcAddress(mygui, "?createWidgetT@Gui@MyGUI@@QEAAPEAVWidget@2@AEBV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@0HHHHUAlign@2@00@Z");
        MG_setPosition = (W_setPos_t)GetProcAddress(mygui, "?setPosition@Widget@MyGUI@@QEAAXHH@Z");
        MG_setVisible = (W_setVisible_t)GetProcAddress(mygui, "?setVisible@Widget@MyGUI@@UEAAX_N@Z");
        MG_setAlpha = (W_setAlpha_t)GetProcAddress(mygui, "?setAlpha@Widget@MyGUI@@QEAAXM@Z");
        MG_setColour = (W_setColour_t)GetProcAddress(mygui, "?setColour@Widget@MyGUI@@QEAAXAEBUColour@2@@Z");
    }
    bool ok = CAM_getViewMatrix && FR_getProjectionMatrix && MG_getGui && MG_guiCreate && MG_setPosition && MG_setVisible;
    LogAvailability(ok, "Formation preview", "the drag shows no placement outlines");
    if (!ok) g_ghostDead = true;
}

// world -> Ogre space shift, the same one the cast uses
static bool GhostShift(void* cam, Vec3& shift)
{
    if (!(CAM_getDerivedPos && KL_ou && GW_getCameraPos && PtrOk(*KL_ou))) return false;
    Vec3 wc = { 0, 0, 0 }, lc = { 0, 0, 0 };
    __try
    {
        GW_getCameraPos(*KL_ou, &wc);
        const Vec3* lp = CAM_getDerivedPos(cam);
        if (!CopyGuarded(&lc, lp, sizeof(lc))) return false;
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    shift.x = wc.x - lc.x; shift.y = wc.y - lc.y; shift.z = wc.z - lc.z;
    return true;
}

static bool ProjectToScreen(const float* V, const float* P, const Vec3& world, const Vec3& shift, int W, int H, int& sx, int& sy)
{
    float x = world.x - shift.x, y = world.y - shift.y, z = world.z - shift.z;
    float vx = V[0] * x + V[1] * y + V[2] * z + V[3];
    float vy = V[4] * x + V[5] * y + V[6] * z + V[7];
    float vz = V[8] * x + V[9] * y + V[10] * z + V[11];
    float vw = V[12] * x + V[13] * y + V[14] * z + V[15];
    float cx = P[0] * vx + P[1] * vy + P[2] * vz + P[3] * vw;
    float cy = P[4] * vx + P[5] * vy + P[6] * vz + P[7] * vw;
    float cw = P[12] * vx + P[13] * vy + P[14] * vz + P[15] * vw;
    if (cw <= 1e-4f) return false;                                  // behind the camera
    float nx = cx / cw, ny = cy / cw;
    if (nx < -1.2f || nx > 1.2f || ny < -1.2f || ny > 1.2f) return false;
    sx = (int)((nx * 0.5f + 0.5f) * W);
    sy = (int)((0.5f - ny * 0.5f) * H);
    return true;
}

static bool TrackOverlays()
{
    if (!MG_getWidgetManager || !MG_registerUnlinker || !MG_destroyWidget) return false;
    void* manager = MG_getWidgetManager();
    if (!manager) return false;
    if (manager != g_overlayLifetime.manager)
    {
        MG_registerUnlinker(manager, &g_overlayLifetime);
        g_overlayLifetime.manager = manager;
    }
    return true;
}

static void DiscardOverlay(OverlayWidget& overlay)
{
    void* widget = overlay.widget;
    overlay = {};
    __try { if (widget) if (void* gui = MG_getGui()) MG_destroyWidget(gui, widget); }
    __except (EXCEPTION_EXECUTE_HANDLER) { ErrorLog("formation: discarding an overlay widget failed"); }
}

static bool MakeOverlay(OverlayWidget& overlay, const char* name, int width, int height,
                        const MgColour& colour, float alpha)
{
    if (overlay.widget) return true;
    if (!MG_getGui || !MG_guiCreate || !MG_setWidgetProperty) return false;
    EngineString type, skin, layer, nm, no, mouse, key;
    if (!StrMakeInline(type, "Widget") || !StrMakeInline(skin, "WhiteSkin") ||
        !StrMakeInline(layer, "Back") || !StrMakeInline(nm, name) ||
        !StrMakeInline(no, "false") || !StrMakeInline(mouse, "NeedMouse") ||
        !StrMakeInline(key, "NeedKey")) return false;
    __try
    {
        void* gui = MG_getGui();
        if (!PtrOk(gui) || !TrackOverlays()) return false;
        overlay.widget = MG_guiCreate(gui, &type, &skin, -100, -100, width, height, ALIGN_DEFAULT, &layer, &nm);
        if (!overlay.widget) return false;
        MG_setWidgetProperty(overlay.widget, &mouse, &no);
        MG_setWidgetProperty(overlay.widget, &key, &no);
        if (MG_setColour) MG_setColour(overlay.widget, &colour);
        if (MG_setAlpha) MG_setAlpha(overlay.widget, alpha);
        MG_setVisible(overlay.widget, false);
        overlay.x = overlay.y = -100;
        return true;
    }
    __except (EXCEPTION_EXECUTE_HANDLER)
    {
        DiscardOverlay(overlay);
        ErrorLog("formation: creating an overlay widget failed");
        return false;
    }
}

static void ShowOverlay(OverlayWidget& overlay, bool visible, int x = 0, int y = 0)
{
    if (!overlay.widget) return;
    if (visible && (overlay.x != x || overlay.y != y))
    {
        MG_setPosition(overlay.widget, x, y);
        overlay.x = x; overlay.y = y;
    }
    if (overlay.visible != visible)
    {
        MG_setVisible(overlay.widget, visible);
        overlay.visible = visible;
    }
}

static int g_previewCount = 0;
static bool g_previewCached = false;
static bool g_previewAborted = false;
static DWORD g_previewCheckedAt = 0;
static SurfacePoint g_previewAnchor = {};
static Vec3 g_previewEnd = {};
static int g_previewMembers = 0, g_previewShape = 0;
static float g_previewSpacing = 0;
static Vec3 g_previewSlots[SQUAD_MAX];

static void GhostHide()
{
    for (int i = 0; i < g_ghostShown; i++)
        if (g_ghost[i].visible) { __try { ShowOverlay(g_ghost[i], false); } __except (EXCEPTION_EXECUTE_HANDLER) { DiscardOverlay(g_ghost[i]); } }
    g_ghostShown = 0;
    g_previewCached = false;
}

// lay the live drag out for the selection and put a marker on every slot
static void GhostUpdate(int n, const SurfacePoint& A, const Vec3& B)
{
    if (g_ghostDead || n <= 0) return;
    void* cam = MainCamera(); if (!cam) { GhostHide(); return; }
    HWND hw = GetForegroundWindow(); RECT rc;
    if (!hw || !GetClientRect(hw, &rc) || rc.right <= 0 || rc.bottom <= 0) { GhostHide(); return; }
    Vec3 shift; if (!GhostShift(cam, shift)) { GhostHide(); return; }
    float V[16], P[16];
    __try
    {
        const float* pv = CAM_getViewMatrix(cam, true); const float* pp = FR_getProjectionMatrix(cam);
        if (!CopyGuarded(V, pv, sizeof(V)) || !CopyGuarded(P, pp, sizeof(P))) { GhostHide(); return; }
    }
    __except (EXCEPTION_EXECUTE_HANDLER) { GhostHide(); return; }
    const DWORD now = GetTickCount();
    if (!g_previewCached || (g_previewAborted && now - g_previewCheckedAt >= 100) || !SameSurface(g_previewAnchor, A) ||
        DistanceXZSquared(g_previewAnchor.point, A.point) != 0 || g_previewAnchor.point.y != A.point.y ||
        DistanceXZSquared(g_previewEnd, B) != 0 || g_previewMembers != n ||
        g_previewShape != g_set.shape || g_previewSpacing != Spacing())
    {
        Vec3 slots[SQUAD_MAX];
        const int count = Layout(g_set.shape, n > SQUAD_MAX ? SQUAD_MAX : n, A.point, B, Spacing(), slots);
        g_previewCount = 0;
        g_previewAborted = false;
        for (int i = 0; i < count; ++i)
        {
            SurfaceHit hit;
            if (ProjectSlot(A, slots[i], hit, &g_previewAborted)) g_previewSlots[g_previewCount++] = hit.surface.point;
        }
        g_previewAnchor = A; g_previewEnd = B; g_previewMembers = n;
        g_previewShape = g_set.shape; g_previewSpacing = Spacing(); g_previewCached = true;
        g_previewCheckedAt = now;
    }
    int displayed = 0;
    for (int i = 0; i < g_previewCount; i++)
    {
        int sx, sy;
        if (!ProjectToScreen(V, P, g_previewSlots[i], shift, rc.right, rc.bottom, sx, sy)) continue;
        OverlayWidget& overlay = g_ghost[displayed];
        __try
        {
            if (!overlay.widget)
            {
                char name[16]; sprintf_s(name, "OK_Ghost%d", displayed);
                if (!MakeOverlay(overlay, name, GHOST_SIZE, GHOST_SIZE, {0.55f, 0.95f, 1.0f, 1.0f}, 0.85f)) break;
                if (displayed >= g_ghostSpan) g_ghostSpan = displayed + 1;
            }
            ShowOverlay(overlay, true, sx - GHOST_SIZE / 2, sy - GHOST_SIZE / 2);
            ++displayed;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) { DiscardOverlay(overlay); g_ghostDead = true; break; }
    }
    for (int i = displayed; i < g_ghostShown; i++)
        if (g_ghost[i].visible) { __try { ShowOverlay(g_ghost[i], false); } __except (EXCEPTION_EXECUTE_HANDLER) { DiscardOverlay(g_ghost[i]); } }
    g_ghostShown = displayed;
}
