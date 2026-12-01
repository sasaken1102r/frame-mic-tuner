// マイクのフィルターの設定（WirePlumber の frame-mic.*）とつながり（pw-link）、自動起動（systemd）の読み書き。
// 外部コマンドは固定の引数だけで呼ぶ。PipeWire・WirePlumber の再起動はしない。
#pragma once

#include "outputs.h"

#include <cstdint>
#include <string>
#include <vector>

/** WirePlumber の設定のキー（contrib/wireplumber/frame-mic-tracker.lua が見ている）。 */
constexpr const char* kEchoCancelKey = "frame-mic.echo-cancel";
constexpr const char* kNoiseSuppressionKey = "frame-mic.noise-suppression";
/** 「一定の雑音を消す」（Frame Mic Tuner のノイズ除去）のオン・オフ。入れたあと Frame を再起動するまでは WirePlumber に無い。 */
constexpr const char* kSteadyNoiseKey = "frame-mic.steady-noise";
/**
 * エコー除去の自動音量調整のオン・オフ。オフのときは Valve のエコー除去の代わりに、自動音量調整なしの方
 * （frame-mic-tuner-denoise.service の frame_mic_ec_*）が入る。入れたあと Frame を再起動するまでは WirePlumber に無い。
 */
constexpr const char* kAutoGainKey = "frame-mic.auto-gain";
/** 自動起動の systemd ユーザーサービスの名前。 */
constexpr const char* kServiceName = "frame-mic-tuner.service";
/** 「一定の雑音を消す」を動かす systemd ユーザーサービス（別の PipeWire のプロセスで filter-chain を動かす）。 */
constexpr const char* kDenoiseServiceName = "frame-mic-tuner-denoise.service";

/** ノイズ除去の段のノード（filter-chain の入口。LADSPA の control はこのノードの Props の params にある）。 */
constexpr const char* kNsNodeName = "ns_capture";
/** ノイズ除去（LADSPA noise_suppressor_mono）の判定の厳しさ（VAD しきい値、%）の param 名と範囲。 */
constexpr const char* kNsVadParam = "noise_suppressor_mono:VAD Threshold (%)";
constexpr double kNsVadMin = 0.0;
constexpr double kNsVadMax = 99.0;
constexpr double kNsVadDefault = 23.0;   ///< SteamOS の既定（Valve の filter-chain の設定）
constexpr double kNsVadStep = 1.0;
/** 余韻（VAD の猶予、ms）の param 名と範囲。 */
constexpr const char* kNsGraceParam = "noise_suppressor_mono:VAD Grace Period (ms)";
constexpr double kNsGraceMin = 0.0;
constexpr double kNsGraceMax = 1000.0;
constexpr double kNsGraceDefault = 500.0;  ///< SteamOS の既定
constexpr double kNsGraceStep = 50.0;

/** 「一定の雑音を消す」の段のノード（filter-chain の入口。LADSPA の control はこのノードの Props の params にある）。 */
constexpr const char* kSteadyNodeName = "frame_mic_denoise_capture";
/** 「一定の雑音を消す」のノード名の頭（つながりの段の見分け。_capture / _source が付く）。 */
constexpr const char* kSteadyStagePrefix = "frame_mic_denoise";
/** 自動音量調整なしのエコー除去のノード名の頭（つながりの段の見分け。_capture / _source が付く）。 */
constexpr const char* kOwnEchoStagePrefix = "frame_mic_ec";
/** 自動音量調整なしのエコー除去が動いているかを見るノード（tracker が見るのと同じ、マイク側の出口）。 */
constexpr const char* kOwnEchoNodeName = "frame_mic_ec_source";
/** 消す強さ（dB）の param 名と範囲（contrib/denoise/frame-mic-denoise.conf。0 dB = 何もしない）。 */
constexpr const char* kSteadyDbParam = "denoise:Strength (dB)";
constexpr double kSteadyDbMin = 0.0;
constexpr double kSteadyDbMax = 40.0;
constexpr double kSteadyDbDefault = 20.0;  ///< frame-mic-denoise.conf の既定
constexpr double kSteadyDbStep = 1.0;

/**
 * 判定の厳しさを範囲に収め、1% 単位に丸める。
 * @param value 値（%）
 * @return 丸めた値
 */
double clampNsVad(double value);

/**
 * 余韻を範囲に収め、10ms 単位に丸める。
 * @param value 値（ms）
 * @return 丸めた値
 */
double clampNsGrace(double value);

/**
 * 一定の雑音を消す強さを範囲に収め、1 dB 単位に丸める。
 * @param value 値（dB）
 * @return 丸めた値
 */
double clampSteadyDb(double value);

/** マイクの音の通り道の 1 段。 */
struct ChainStage {
    enum class Kind {
        Eq,                ///< EQ（音質補正。eq_capture / eq_source）
        EchoCancel,        ///< エコー除去（echo_cancel_capture / echo_cancel_source）
        NoiseSuppression,  ///< ノイズ除去（ns_* / dsp_*）
        SteadyNoise,       ///< 一定の雑音を消す（frame_mic_denoise_capture / frame_mic_denoise_source）
        Other,             ///< 知らないフィルター（name に接頭辞）
    };
    Kind kind = Kind::Other;
    std::string name;  ///< ノードの接頭辞（例: "echo_cancel"）
};

/** 自動起動（systemctl --user is-enabled）の状態。 */
enum class Autostart {
    Unknown,   ///< 読めない（systemctl が動かないなど）
    Missing,   ///< ユニットファイルが無い（not-found）
    Enabled,   ///< 有効（SteamVR と一緒に起動する）
    Disabled,  ///< 無効
};

/** 表示する失敗の種類（文言は i18n の表から引く）。 */
enum class MicError {
    None,
    ReadSettings,    ///< 設定を読めない（wpctl）
    NotInstalled,    ///< 設定が見つからない（切り替えの仕組みが入っていない）
    ReadLinks,       ///< つながりを読めない（pw-link）
    WriteSettings,   ///< 切り替えに失敗（wpctl）
    WriteAutostart,  ///< 自動起動の切り替えに失敗（systemctl）
    WriteNsParams,   ///< ノイズ除去の強さを変えられない（pw-cli）
    WriteEcho,       ///< プリセットのうち、エコー除去の切り替えに失敗（wpctl）
    WriteNs,         ///< プリセットのうち、ノイズ除去の切り替えに失敗（wpctl）
    WriteSteady,     ///< 一定の雑音を消すの切り替えに失敗（wpctl）
    WriteGain,       ///< 自動音量調整の切り替えに失敗（wpctl）
    WriteSteadyDb,   ///< 一定の雑音を消す強さを変えられない（pw-cli）
    WriteMute,       ///< ミュートを解除できない（wpctl set-mute ... 0）
    WriteMuteOn,     ///< ミュートできない（wpctl set-mute ... 1）
    WriteOutput,     ///< 音の出口を切り替えられない（wpctl set-default）
    WriteInput,      ///< 使うマイクを切り替えられない（wpctl set-default）
};

/** ノイズ除去の段の今の値（pw-dump ns_capture から読む）。 */
struct NsParams {
    bool nodeKnown = false;   ///< ns_capture が見つかったか
    int nodeId = -1;          ///< そのノードの id（PipeWire がノードを作り直すと変わる）
    bool vadKnown = false;
    double vad = 0.0;         ///< 判定の厳しさ（VAD しきい値、%）
    bool graceKnown = false;
    double grace = 0.0;       ///< 余韻（VAD の猶予、ms）
};

/** 「一定の雑音を消す」の段の今の値（pw-dump frame_mic_denoise_capture から読む）。 */
struct SteadyParams {
    bool nodeKnown = false;  ///< frame_mic_denoise_capture が見つかったか（無い = frame-mic-tuner-denoise.service が動いていない）
    int nodeId = -1;         ///< そのノードの id（サービスが起動し直すと変わる）
    bool dbKnown = false;
    double db = 0.0;         ///< 消す強さ（dB）
};

/** ある時点のマイクの状態（ワーカーが読み、画面が写しを使う）。 */
struct MicState {
    bool loaded = false;        ///< 一度でも読んだか
    bool echoKnown = false;     ///< エコー除去の値が読めたか
    bool echo = false;          ///< エコー除去（true = オン）
    bool nsKnown = false;       ///< ノイズ除去の値が読めたか
    bool ns = false;            ///< ノイズ除去（true = オン）
    bool steadyKnown = false;   ///< 一定の雑音を消すの値が読めたか
    bool steady = false;        ///< 一定の雑音を消す（true = オン）
    bool steadyMissing = false; ///< ほかの設定は読めたのに frame-mic.steady-noise が無い（入れたあと Frame をまだ再起動していない）
    /// 0.4.0 から更新して再起動する前（steadyMissing の扱い）だが、WirePlumber には frame-mic.steady-noise が true で残っている
    bool steadyLeftOn = false;
    bool gainKnown = false;     ///< 自動音量調整の値が読めたか
    bool gain = true;           ///< 自動音量調整（true = オン。読めないときもオンとして扱う。WirePlumber の既定と同じ）
    bool gainMissing = false;   ///< ほかの設定は読めたのに frame-mic.auto-gain が無い（入れたあと Frame をまだ再起動していない）
    bool linksKnown = false;    ///< マイクから出力までのつながりをたどれたか
    bool inUse = false;         ///< マイク使用中（通り道にフィルターが入っているか、既定のマイクから録っているアプリがいる）
    bool muteKnown = false;     ///< 既定のマイクのミュートが読めたか
    bool muted = false;         ///< 既定のマイクがミュートされている（Steam・wpctl・aux ボタンなど、どこから入っても）
    std::vector<ChainStage> chain;   ///< マイクと出力の間に入っているフィルター（順番どおり）
    std::vector<std::string> users;  ///< マイクから音を取っているノード（--print 用）
    Autostart autostart = Autostart::Unknown;
    NsParams nsParams;          ///< ノイズ除去の強さ
    bool nsApplied = true;      ///< ノイズ除去の強さの「かけたい値」を今のノードにかけ終えている（かけたい値が無いときも true）
    SteadyParams steadyParams;  ///< 一定の雑音を消す強さ
    /// 自動音量調整なしのエコー除去（frame_mic_ec_source）があるか。自動音量調整がオフでエコー除去がオンのときだけ読む
    /// （ほかのときは使わないので、毎秒の pw-dump を増やさない）。同じプロセスでも、エコー除去のモジュールは nofail で
    /// 読み込むので、一定の雑音を消すのノードがあっても、こちらは無いことがある
    bool ownEchoKnown = false;
    bool steadyApplied = true;  ///< 一定の雑音を消す強さの「かけたい値」を今のノードにかけ終えている（かけたい値が無いときも true）
    AudioDevices devices;       ///< 音の出口とマイクの一覧と、今の既定
    MicError readError = MicError::None;   ///< 直近の読み取りの失敗
    MicError writeError = MicError::None;  ///< 直近の書き込みの失敗（次に成功するまで残す）
    uint64_t writesDone = 0;    ///< この状態を覚えたときに終わっていた書き込みの数（受付番号と比べる。描き直しの判定には使わない）
    std::string rawLinks;       ///< pw-link -l の出力のうちマイクに関わる行（--print 用）
};

/**
 * 「wpctl settings キー」の出力から値を読む（例: "Value: true (Saved: true)"）。
 * @param text 出力
 * @param value 読めたときの書き込み先
 * @return 読めたら true（"Setting '...' not found" などは false）
 */
bool parseSettingValue(const std::string& text, bool& value);

/**
 * 「wpctl settings」（キーなし、全設定の一覧）の出力から、1 つの設定の値を読む。
 * 形: "- Id: キー" の行から次の "- Id:" までの間にある "Value: true\t[Saved: true]"。
 * @param text 出力
 * @param key 設定のキー
 * @param value 読めたときの書き込み先
 * @return 読めたら true（キーが一覧に無いときは false）
 */
bool parseSettingFromList(const std::string& text, const std::string& key, bool& value);

/**
 * 「pw-link -l」の出力から、マイクから出力（alsa_loopback_stream.alsa_input...）までの通り道をたどる。
 * @param text 出力
 * @param state chain・inUse・linksKnown・users・rawLinks を書き込む
 */
void parseLinks(const std::string& text, MicState& state);

/**
 * 「systemctl --user is-enabled」の出力を状態にする。
 * @param text 出力
 * @return 状態
 */
Autostart parseAutostart(const std::string& text);

/**
 * 「wpctl get-volume @DEFAULT_AUDIO_SOURCE@」の出力からミュートを読む（例: "Volume: 1.00 [MUTED]"）。
 * @param text 出力
 * @param muted 読めたときの書き込み先（[MUTED] があれば true）
 * @return 読めたら true（"Volume:" で始まらない出力は false）
 */
bool parseMute(const std::string& text, bool& muted);

/**
 * 既定のマイクをミュートする・解除する（wpctl set-mute @DEFAULT_AUDIO_SOURCE@ 1|0）。なったかは読み返して確かめる。
 * @param muted ミュートするなら true、解除するなら false
 * @return そうなったら true
 */
bool writeMute(bool muted);

/**
 * 「pw-dump ns_capture」の出力（JSON）から、ノードの id と判定の厳しさ・余韻を読む。
 * @param text 出力
 * @return 読めた値（ノードが無ければ nodeKnown = false）
 */
NsParams parseNsDump(const std::string& text);

/**
 * ノイズ除去の段の今の値を読む（pw-dump ns_capture）。
 * @return 読めた値
 */
NsParams readNsParams();

/**
 * ノイズ除去の段に、判定の厳しさと余韻を書く（pw-cli set-param <id> Props '{ params = [ ... ] }'）。
 * 値は範囲に丸めてから文字列にする。PipeWire の再起動はしない（その場で効く）。
 * @param nodeId ns_capture の id
 * @param vad 判定の厳しさ（%）
 * @param grace 余韻（ms）
 * @return 書けたら true
 */
bool writeNsParams(int nodeId, double vad, double grace);

/**
 * 書いた値が読み返しにまだ出ていないノイズ除去の段。PipeWire 1.6 は、起動してから一度も動いていない
 * フィルターに書いた値を覚えるだけで、読み返し（pw-dump の Props）は前の値のまま。マイクを使い始めると、覚えた値が効いて読み返しにも出る。
 */
struct NsHiddenWrite {
    int nodeId = -1;          ///< そのノードの id（-1 = 隠れていない）
    double staleVad = 0.0;    ///< 読み返しに出ている前の値
    double staleGrace = 0.0;
};

/**
 * 書いた直後に読んだ値から、書いた値が隠れているかを決める。
 * @param read 書いた直後に読んだ値
 * @param nodeId 書いたノードの id
 * @param vad 書いた判定の厳しさ（%）
 * @param grace 書いた余韻（ms）
 * @return 隠れていればそのノードと前の値（読み返しが書いた値と同じなら nodeId = -1）
 */
NsHiddenWrite noteNsWrite(const NsParams& read, int nodeId, double vad, double grace);

/**
 * 隠れている書いた値を、読んだ前の値の代わりに見せる。読んだ値が前の値でも書いた値でもない
 * （ほかから変えた・ノードが作り直された）ときは、隠れている印を消す。
 * @param read 読んだ値（前の値なら書いた値に置き換える）
 * @param hidden 隠れている印
 * @param vad 書いた判定の厳しさ（%）
 * @param grace 書いた余韻（ms）
 */
void showHiddenNs(NsParams& read, NsHiddenWrite& hidden, double vad, double grace);

/**
 * 出口の設定をかけるときに、ノイズ除去の強さを書くか。今と同じなら書かない。ただし書いた値が隠れているノードには、
 * 読み返し（前の値）が同じでも必ず書く（PipeWire が覚えているのは別の値かもしれない）。
 * @param now 今読んだ値（生の読み返し）
 * @param vad かける判定の厳しさ（%）
 * @param grace かける余韻（ms）
 * @param onlyIfChanged 今と同じものは書かないか
 * @param hidden 隠れている印
 * @return 書くなら true
 */
bool needNsWrite(const NsParams& now, double vad, double grace, bool onlyIfChanged, const NsHiddenWrite& hidden);

/**
 * 「pw-dump frame_mic_denoise_capture」の出力（JSON）から、ノードの id と消す強さを読む。
 * @param text 出力
 * @return 読めた値（ノードが無ければ nodeKnown = false）
 */
SteadyParams parseSteadyDump(const std::string& text);

/**
 * 「pw-dump <ノード名>」の出力（JSON）に、その名前のノードがあるか。
 * @param text 出力
 * @param nodeName ノード名（例: kOwnEchoNodeName）
 * @return あれば true
 */
bool parseNodePresent(const std::string& text, const char* nodeName);

/**
 * 一定の雑音を消す段の今の値を読む（pw-dump frame_mic_denoise_capture）。
 * @return 読めた値
 */
SteadyParams readSteadyParams();

/**
 * 一定の雑音を消す段に、消す強さを書く（pw-cli set-param <id> Props '{ params = [ "denoise:Strength (dB)" N ] }'）。
 * 値は範囲に丸めてから文字列にする。PipeWire の再起動はしない（その場で効く）。
 * @param nodeId frame_mic_denoise_capture の id
 * @param db 消す強さ（dB）
 * @return 書けたら true
 */
bool writeSteadyParams(int nodeId, double db);

/**
 * 書いた値が読み返しにまだ出ていない「一定の雑音を消す」の段（NsHiddenWrite と同じ、PipeWire 1.6 の動き。
 * オフの間は WirePlumber がつながないので、一度も動いていないことが多い）。
 */
struct SteadyHiddenWrite {
    int nodeId = -1;       ///< そのノードの id（-1 = 隠れていない）
    double staleDb = 0.0;  ///< 読み返しに出ている前の値
};

/**
 * 書いた直後に読んだ値から、書いた値が隠れているかを決める。
 * @param read 書いた直後に読んだ値
 * @param nodeId 書いたノードの id
 * @param db 書いた強さ（dB）
 * @return 隠れていればそのノードと前の値（読み返しが書いた値と同じなら nodeId = -1）
 */
SteadyHiddenWrite noteSteadyWrite(const SteadyParams& read, int nodeId, double db);

/**
 * 隠れている書いた値を、読んだ前の値の代わりに見せる（showHiddenNs と同じ決まり）。
 * @param read 読んだ値（前の値なら書いた値に置き換える）
 * @param hidden 隠れている印
 * @param db 書いた強さ（dB）
 */
void showHiddenSteady(SteadyParams& read, SteadyHiddenWrite& hidden, double db);

/**
 * 出口の設定をかけるときに、一定の雑音を消す強さを書くか（needNsWrite と同じ決まり）。
 * @param now 今読んだ値（生の読み返し）
 * @param db かける強さ（dB）
 * @param onlyIfChanged 今と同じものは書かないか
 * @param hidden 隠れている印
 * @return 書くなら true
 */
bool needSteadyWrite(const SteadyParams& now, double db, bool onlyIfChanged, const SteadyHiddenWrite& hidden);

/**
 * 「wpctl settings」の一覧の出力から、3 つの設定（エコー除去・ノイズ除去・一定の雑音を消す）を読む。
 * エコー除去・ノイズ除去が無ければ readError = NotInstalled。一定の雑音を消すだけが無いときは失敗にせず、
 * steadyMissing を立てる（入れたあと Frame をまだ再起動していない。古い WirePlumber の設定のまま）。
 * @param text 出力
 * @param state echoKnown・echo・nsKnown・ns・steadyKnown・steady・steadyMissing・readError を書き込む
 */
void parseSettingsList(const std::string& text, MicState& state);

/**
 * 設定・つながり・ミュート・自動起動・ノイズ除去の強さをまとめて読む（外部コマンドを最大 7 回呼ぶ。1 回 10〜40ms 程度）。
 * @param withAutostart 自動起動の状態も読むか（false なら autostart は Unknown のまま）
 * @return 読んだ状態（writeError は None）
 */
MicState readMicState(bool withAutostart = true);

/**
 * 画面に出す中身が同じか（描き直しが要らないか）。
 * @param a 状態
 * @param b 状態
 * @return 同じなら true
 */
bool sameMicState(const MicState& a, const MicState& b);

/**
 * WirePlumber の設定を書き、保存する（wpctl settings --save キー true|false）。
 * @param key kEchoCancelKey・kNoiseSuppressionKey・kSteadyNoiseKey
 * @param value 書く値
 * @return 書けたら true
 */
bool writeSetting(const char* key, bool value);

/**
 * 自動起動を切り替える（systemctl --user enable|disable frame-mic-tuner.service）。
 * start / --now はしない（いま動いているインスタンスとぶつからないように）。
 * @param enable 有効にするなら true
 * @return 成功したら true
 */
bool writeAutostart(bool enable);

/**
 * つながりを「マイク → 音質補正 → … → 出力」の形の 1 行にする（ログ・--print 用、日本語）。
 * @param state 状態
 * @return 1 行
 */
std::string describeChain(const MicState& state);
