// とびだせ どうぶつの森 (JPN) 用 CTRPluginFramework プラグイン  第1弾
//  - ビルド基盤の確認
//  - 日本語の階層メニュー骨格(未実装項目は「第2弾」表示)
//  - 実動作する機能: 情報表示 / メモリ読み書き / 値ロック
//
// 使用APIは CTRPF の基本機能のみ (PluginMenu / MenuFolder / MenuEntry /
// Keyboard / MessageBox / OSD::Notify / Process::Read・Write)。
// C++11 (-std=gnu++11, 例外・RTTI無効) で書いています。

#include <3ds.h>
#include <CTRPluginFramework.hpp>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace CTRPluginFramework
{
    // ------------------------------------------------------------
    //  タイトル判定
    // ------------------------------------------------------------
    static const u32 TID_LOW_JPN        = 0x00086200; // とび森 (無印)
    static const u32 TID_LOW_JPN_AMIIBO = 0x00198D00; // とび森 amiibo+

    static u32 TitleLow(void)
    {
        return (u32)(Process::GetTitleID() & 0xFFFFFFFFULL);
    }

    static bool IsSupportedTitle(void)
    {
        u32 t = TitleLow();
        return t == TID_LOW_JPN || t == TID_LOW_JPN_AMIIBO;
    }

    static const char *RegionName(void)
    {
        switch (TitleLow())
        {
            case TID_LOW_JPN:        return "日本版 (無印)";
            case TID_LOW_JPN_AMIIBO: return "日本版 (amiibo+)";
            default:                 return "非対応タイトル";
        }
    }

    // ------------------------------------------------------------
    //  共通ヘルパー
    // ------------------------------------------------------------
    static void ComingSoon(MenuEntry *)
    {
        OSD::Notify("この機能は第2弾で実装予定です");
    }

    static bool AskHex(const char *msg, u32 &out)
    {
        Keyboard kb(msg);
        kb.IsHexadecimal(true);
        return kb.Open(out) == 0;
    }

    static const char *const kTypeNames[4] = { "8bit", "16bit", "32bit", "float" };

    static bool AskType(int &type)
    {
        std::vector<std::string> opts;
        opts.push_back("8bit  (1バイト)");
        opts.push_back("16bit (2バイト)");
        opts.push_back("32bit (4バイト)");
        opts.push_back("float (小数)");
        Keyboard kb("サイズを選択", opts);
        int c = kb.Open();
        if (c < 0 || c > 3)
            return false;
        type = c;
        return true;
    }

    // 値入力: 整数は16進、floatは小数。結果は32bitの生値(raw)で返す
    static bool AskValue(int type, u32 &raw)
    {
        raw = 0;
        if (type == 3)
        {
            float f = 0.0f;
            Keyboard kb("値を入力 (小数)");
            if (kb.Open(f) != 0)
                return false;
            memcpy(&raw, &f, sizeof(raw));
            return true;
        }
        return AskHex("値を入力 (16進)", raw);
    }

    static bool ReadTyped(u32 addr, int type, u32 &raw)
    {
        raw = 0;
        switch (type)
        {
            case 0: { u8  v = 0; if (!Process::Read8(addr, v))  return false; raw = v; return true; }
            case 1: { u16 v = 0; if (!Process::Read16(addr, v)) return false; raw = v; return true; }
            default: return Process::Read32(addr, raw);
        }
    }

    static bool WriteTyped(u32 addr, int type, u32 raw)
    {
        switch (type)
        {
            case 0:  return Process::Write8(addr, (u8)raw);
            case 1:  return Process::Write16(addr, (u16)raw);
            default: return Process::Write32(addr, raw);
        }
    }

    // printf の %f に依存しない小数表示
    static std::string FloatStr(float f)
    {
        bool neg = f < 0.0f;
        if (neg) f = -f;
        if (!(f < 1.0e9f))
            return "(範囲外)";
        u32 whole = (u32)f;
        u32 frac  = (u32)((f - (float)whole) * 1000.0f);
        char buf[32];
        snprintf(buf, sizeof(buf), "%s%u.%03u", neg ? "-" : "", (unsigned)whole, (unsigned)frac);
        return std::string(buf);
    }

    // 誤書き込み防止の確認
    static bool Confirm(const std::string &msg)
    {
        std::vector<std::string> opts;
        opts.push_back("書き込む");
        opts.push_back("キャンセル");
        Keyboard kb(msg, opts);
        return kb.Open() == 0;
    }

    // ------------------------------------------------------------
    //  情報
    // ------------------------------------------------------------
    static void ShowInfo(MenuEntry *)
    {
        u64 tid = Process::GetTitleID();
        char buf[256];
        snprintf(buf, sizeof(buf),
                 "タイトルID: %08X%08X\n判定: %s\nプラグイン: 第1弾 (v0.1.0)\n対応: %s",
                 (unsigned)(tid >> 32), (unsigned)(tid & 0xFFFFFFFFULL),
                 RegionName(),
                 IsSupportedTitle() ? "OK" : "このタイトルは対象外です");
        MessageBox("情報", std::string(buf))();
    }

    // ------------------------------------------------------------
    //  メモリツール (実動作)
    // ------------------------------------------------------------
    static void MemRead(MenuEntry *)
    {
        u32 addr = 0;
        if (!AskHex("アドレス (16進)", addr))
            return;
        int type = 0;
        if (!AskType(type))
            return;
        u32 raw = 0;
        if (!ReadTyped(addr, type, raw))
        {
            OSD::Notify("読み出し失敗: 無効なアドレスです");
            return;
        }
        char buf[160];
        snprintf(buf, sizeof(buf), "[%08X] %s\n16進: %X\n10進: %u",
                 (unsigned)addr, kTypeNames[type], (unsigned)raw, (unsigned)raw);
        std::string msg(buf);
        if (type == 3)
        {
            float f = 0.0f;
            memcpy(&f, &raw, sizeof(f));
            msg += "\n小数: " + FloatStr(f);
        }
        MessageBox("メモリ読み出し", msg)();
    }

    static void MemWrite(MenuEntry *)
    {
        u32 addr = 0;
        if (!AskHex("アドレス (16進)", addr))
            return;
        int type = 0;
        if (!AskType(type))
            return;
        u32 raw = 0;
        if (!AskValue(type, raw))
            return;
        char buf[96];
        snprintf(buf, sizeof(buf), "[%08X] %s に %X を書き込みますか?",
                 (unsigned)addr, kTypeNames[type], (unsigned)raw);
        if (!Confirm(std::string(buf)))
            return;
        if (WriteTyped(addr, type, raw))
            OSD::Notify("書き込み成功");
        else
            OSD::Notify("書き込み失敗: 無効なアドレスです");
    }

    // 値ロック: 設定(歯車)で アドレス/サイズ/値 を決め、ONの間は毎フレーム書き込む
    struct MemLock
    {
        u32 addr;
        u32 raw;
        int type;
    };
    static MemLock g_locks[4] = {};

    template <int N>
    static void LockSetup(MenuEntry *)
    {
        MemLock &l = g_locks[N];
        u32 addr = 0;
        if (!AskHex("ロックするアドレス (16進)", addr))
            return;
        int type = 0;
        if (!AskType(type))
            return;
        u32 raw = 0;
        if (!AskValue(type, raw))
            return;
        l.addr = addr;
        l.type = type;
        l.raw  = raw;
        OSD::Notify("ロックを設定しました (エントリをONにすると有効)");
    }

    template <int N>
    static void LockTick(MenuEntry *)
    {
        const MemLock &l = g_locks[N];
        if (l.addr != 0)
            WriteTyped(l.addr, l.type, l.raw);
    }

    // ------------------------------------------------------------
    //  メニュー骨格 (未実装項目は第2弾で実装)
    // ------------------------------------------------------------
    static void AddStubs(MenuFolder *folder, const char *const *names, size_t count)
    {
        for (size_t i = 0; i < count; ++i)
            *folder += new MenuEntry(names[i], nullptr, ComingSoon, "第2弾で実装予定");
    }

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))

    static void BuildEconomy(PluginMenu &menu)
    {
        static const char *const names[] = {
            "手持ちベル 自由設定・ロック",
            "ATM貯金残高 自由設定",
            "ふるさとチケット枚数 設定",
            "南の島メダル枚数 設定",
            "バッジ全24種 ランク個別変更",
            "バッジ 一括ゴールド化",
            "ローン即時完済",
            "残債額 操作",
            "カブ価(午前) 自由設定",
            "カブ価(午後) 自由設定",
            "R・パーカーズ 高額買取アイテム指定",
            "R・パーカーズ 買取倍率変更"
        };
        MenuFolder *f = new MenuFolder("経済・通貨・ステータス");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildInventory(PluginMenu &menu)
    {
        static const char *const names[] = {
            "アイテムID 直接入力召喚",
            "アイテム名検索召喚 (日本語/英語)",
            "ポケット全16枠 一括埋め",
            "ポケット全消去 (ゴミ・岩含む)",
            "アイテム無限使用",
            "全カタログ コンプリート",
            "セット召喚: 金の道具一式",
            "セット召喚: 全風船・シャボン玉・ハンマー等",
            "セット召喚: 非売品レア家具",
            "セット召喚: 全交配花",
            "手紙ボックス編集 (添付/差出人/本文)"
        };
        MenuFolder *f = new MenuFolder("インベントリ・アイテム生成");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildWorld(PluginMenu &menu)
    {
        static const char *const names[] = {
            "歩きながらドロップ",
            "ボタン長押し 連続ばらまき",
            "埋め込み状態切替 (通常/地面埋め/落とし穴)",
            "どこでも配置 (制限解除)",
            "広範囲一括ペイント (1x1〜9x9)",
            "広範囲一括消去 (1x1〜9x9)",
            "雑草 全消去",
            "枯れ花 一括復活・水やり",
            "埋蔵アイテム 一括掘り起こし",
            "木・低木の季節/開花状態変更",
            "建物・公共事業の座標移動",
            "地面タイル・地形変更"
        };
        MenuFolder *f = new MenuFolder("ワールド・建築エディタ");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildPlayer(PluginMenu &menu)
    {
        static const char *const names[] = {
            "移動速度倍率 (0.5〜15.0倍)",
            "壁抜けモード",
            "空中浮遊・地中潜航 (R+十字キー)",
            "下画面マップ タッチワープ",
            "座標ブックマーク (8枠)",
            "無限ダッシュ",
            "プレイヤーサイズ変更",
            "透明化",
            "高速回転スピン",
            "ムーンウォーク",
            "全ししょーリアクション",
            "NPC専用モーション 強制実行",
            "見た目変更 (髪型/髪色/目/瞳/性別/肌/日焼け)",
            "ソパカ(TPC) 情報書き換え",
            "マイデザイン 全スロット編集解除"
        };
        MenuFolder *f = new MenuFolder("プレイヤー・移動・見た目");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildOnline(PluginMenu &menu)
    {
        static const char *const names[] = {
            "通信維持 (Keep-Alive)",
            "オンライン アンチクラッシュ防衛",
            "他人の村・島でドロップ/回収",
            "チャット文字数制限 解除",
            "定型文 ワンタップ送信",
            "チャット履歴コピー・連投",
            "かっぺい演出スキップ・即出発",
            "島ツアー時間 無限",
            "島ツアー メダル倍率変更",
            "スマホWebチャット連携 (soc HTTPサーバー)"
        };
        MenuFolder *f = new MenuFolder("Pretendo・オンライン");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildVillage(PluginMenu &menu)
    {
        static const char *const names[] = {
            "住人一覧・目の前に呼び出し",
            "引っ越しフラグ 発生/阻止",
            "キャンプ場に好きな住人を召喚",
            "住人の口癖・挨拶・服装変更",
            "親密度MAX固定",
            "ゲーム内時間 早送り/巻き戻し/停止",
            "天候変更 (快晴〜流星群)",
            "商店街 全施設オープン・最大グレード",
            "24時間営業モード",
            "公共事業 全アンロック・募金100%",
            "自宅 最大増築・隠し倉庫解放"
        };
        MenuFolder *f = new MenuFolder("住人・施設・時間・天候");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildSystem(PluginMenu &menu)
    {
        static const char *const names[] = {
            "起動時セーブバックアップ (SD退避)",
            "360度フリーカメラ",
            "HUD非表示 (スクショ用)",
            "60FPS化パッチ"
        };
        MenuFolder *f = new MenuFolder("カメラ・システム");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildOriginal(PluginMenu &menu)
    {
        static const char *const names[] = {
            "チートのプリセット保存・一括ON/OFF",
            "セーブ安全チェック (異常値の検出)",
            "カブ価 損益シミュレータ",
            "村の統計ビューア"
        };
        MenuFolder *f = new MenuFolder("オリジナル機能");
        AddStubs(f, names, ARRAY_LEN(names));
        menu += f;
    }

    static void BuildTools(PluginMenu &menu)
    {
        MenuFolder *f = new MenuFolder("メモリツール (実動作)");
        *f += new MenuEntry("メモリ読み出し", nullptr, MemRead,
                            "指定アドレスの値を読み出して表示します。");
        *f += new MenuEntry("メモリ書き込み", nullptr, MemWrite,
                            "指定アドレスへ値を書き込みます。誤ったアドレスはセーブを壊す恐れがあります。");
        *f += new MenuEntry("値ロック 1", LockTick<0>, LockSetup<0>,
                            "歯車で アドレス/サイズ/値 を設定し、ONの間 毎フレーム書き込みます。");
        *f += new MenuEntry("値ロック 2", LockTick<1>, LockSetup<1>,
                            "歯車で アドレス/サイズ/値 を設定し、ONの間 毎フレーム書き込みます。");
        *f += new MenuEntry("値ロック 3", LockTick<2>, LockSetup<2>,
                            "歯車で アドレス/サイズ/値 を設定し、ONの間 毎フレーム書き込みます。");
        *f += new MenuEntry("値ロック 4", LockTick<3>, LockSetup<3>,
                            "歯車で アドレス/サイズ/値 を設定し、ONの間 毎フレーム書き込みます。");
        menu += f;
    }

    static void BuildInfo(PluginMenu &menu)
    {
        MenuFolder *f = new MenuFolder("情報");
        *f += new MenuEntry("バージョン・タイトル確認", nullptr, ShowInfo,
                            "タイトルIDと対応状況を表示します。");
        menu += f;
    }

    static void InitMenu(PluginMenu &menu)
    {
        BuildEconomy(menu);
        BuildInventory(menu);
        BuildWorld(menu);
        BuildPlayer(menu);
        BuildOnline(menu);
        BuildVillage(menu);
        BuildSystem(menu);
        BuildOriginal(menu);
        BuildTools(menu);
        BuildInfo(menu);
    }

    // ------------------------------------------------------------
    //  CTRPF 必須フック
    // ------------------------------------------------------------
    void PatchProcess(FwkSettings &settings)
    {
        (void)settings;
    }

    void OnProcessExit(void)
    {
    }

    int main(void)
    {
        PluginMenu *menu = new PluginMenu("ACNL ULTIMATE", 0, 1, 0,
            "とびだせ どうぶつの森 用プラグイン\n第1弾: ビルド基盤 + メニュー骨格 + メモリツール");

        menu->SynchronizeWithFrame(true);
        InitMenu(*menu);

        if (IsSupportedTitle())
            OSD::Notify("ACNL ULTIMATE 起動 (Selectでメニュー)");
        else
            OSD::Notify("警告: とび森(JPN)以外のタイトルです");

        menu->Run();
        delete menu;
        return 0;
    }
}
