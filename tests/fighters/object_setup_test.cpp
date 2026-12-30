#include "object_setup_fixture.h"
#include "fighters/iku.h"
#include "fighters/remilia.h"
#include "fighters/tenshi.h"
#include "fighters/patchouli.h"
#include "fighters/suwako.h"
#include "fighters/youmu.h"
#include "fighters/aya.h"
#include "fighters/komachi.h"
#include "fighters/yukari.h"
#include "fighters/meirin.h"
#include "fighters/suika.h"
#include "fighters/namazu.h"
#include "fighters/alice.h"
#include "fighters/sakuya.h"
#include "fighters/marisa.h"
#include "fighters/sanae.h"
#include "fighters/utsuho.h"
#include "fighters/reimu.h"
#include "fighters/chirno.h"
#include "fighters/udonge.h"
#include "fighters/yuyuko.h"

#define FIGHTER_FIXTURE(Fighter, Object)                                        \
    template CHandleManagerEx<Object>::~CHandleManagerEx();                      \
    void Fighter::Update() { assert(false); }                                   \
    void Fighter::InitializeAction() { assert(false); }                         \
    void Fighter::HandleInput() { assert(false); }                              \
    void Fighter::CpuInput() { assert(false); }                                 \
    void Fighter::StoryInput() { assert(false); }                               \
    bool Fighter::HandleCustomEvent(int) { assert(false); return false; }

#define OBJECT_FIXTURE(Fighter, Object)                                         \
    FIGHTER_FIXTURE(Fighter, Object)                                            \
    void Object::Update() { assert(false); }

FIGHTER_FIXTURE(Remilia, RemiliaObject)
OBJECT_FIXTURE(Yuyuko, YuyukoObject)
OBJECT_FIXTURE(Iku, IkuObject)
OBJECT_FIXTURE(Udonge, UdongeObject)
OBJECT_FIXTURE(Tenshi, TenshiObject)
OBJECT_FIXTURE(Patchouli, PatchouliObject)
OBJECT_FIXTURE(Suwako, SuwakoObject)
OBJECT_FIXTURE(Youmu, YoumuObject)
FIGHTER_FIXTURE(Aya, AyaObject)
FIGHTER_FIXTURE(Komachi, KomachiObject)
OBJECT_FIXTURE(Yukari, YukariObject)
OBJECT_FIXTURE(Meirin, MeirinObject)
OBJECT_FIXTURE(Suika, SuikaObject)
OBJECT_FIXTURE(Namazu, NamazuObject)
OBJECT_FIXTURE(Alice, AliceObject)
OBJECT_FIXTURE(Sakuya, SakuyaObject)
OBJECT_FIXTURE(Marisa, MarisaObject)
OBJECT_FIXTURE(Sanae, SanaeObject)
OBJECT_FIXTURE(Utsuho, UtsuhoObject)
void Utsuho::Draw() { assert(false); }
OBJECT_FIXTURE(Reimu, ReimuObject)
OBJECT_FIXTURE(Chirno, ChirnoObject)
#undef OBJECT_FIXTURE
#undef FIGHTER_FIXTURE

#include "remilia_object_checks.h"
#include "yuyuko_object_checks.h"
#include "iku_object_checks.h"
#include "udonge_object_checks.h"
#include "tenshi_object_checks.h"
#include "patchouli_object_checks.h"
#include "suwako_object_checks.h"
#include "youmu_object_checks.h"
#include "aya_object_checks.h"
#include "komachi_object_checks.h"
#include "yukari_object_checks.h"
#include "meirin_object_checks.h"
#include "suika_object_checks.h"
#include "namazu_object_checks.h"
#include "alice_object_checks.h"
#include "sakuya_object_checks.h"
#include "marisa_object_checks.h"
#include "sanae_object_checks.h"
#include "utsuho_object_checks.h"
#include "reimu_object_checks.h"
#include "chirno_object_checks.h"

int main() {
    RemiliaObjects::Run();
    YuyukoObjects::Run();
    IkuObjects::Run();
    UdongeObjects::Run();
    TenshiObjects::Run();
    PatchouliObjects::Run();
    SuwakoObjects::Run();
    YoumuObjects::Run();
    AyaObjects::Run();
    KomachiObjects::Run();
    YukariObjects::Run();
    MeirinObjects::Run();
    SuikaObjects::Run();
    NamazuObjects::Run();
    AliceObjects::Run();
    SakuyaObjects::Run();
    MarisaObjects::Run();
    SanaeObjects::Run();
    UtsuhoObjects::Run();
    ReimuObjects::Run();
    ChirnoObjects::Run();
    assert(g_CommonCharacterPatterns.empty() && g_CommonCharacterTextures.empty());
    return 0;
}
