// The mod's own texts in the 13 languages of the game. The log stays in English.
// The index is the game's language number (GET_CURRENT_LANGUAGE): 0 English ... 12 Simplified Chinese.
// {1} and {2} are the numbers, so each language can put them where it needs them.
// Corrections from native speakers are welcome.
#pragma once
#include <cstring>
#include <string>

namespace bb {

enum class Msg { Amount, Bought, NoMore, NoReaction, Count };
constexpr int kLanguages = 13, kMsgs = static_cast<int>(Msg::Count);

// The code the ini file uses for each language number.
inline const char* LanguageCode(int language) {
    static const char* codes[kLanguages] = {"en", "fr", "de", "it", "es", "pt", "pl", "ru", "ko", "zh-tw", "ja", "es-mx", "zh-cn"};
    return language >= 0 && language < kLanguages ? codes[language] : "en";
}

// -1 for "auto" or a code that is not known.
inline int LanguageFromCode(const char* code) {
    for (int i = 0; i < kLanguages; ++i) if (_stricmp(code, LanguageCode(i)) == 0) return i;
    return -1;
}

inline const char* Tr(int language, Msg msg) {
    static const char* const t[kLanguages][kMsgs] = {
        {   // 0 English
            "Amount: {1}", "Bought {1} of {2}", "No money or room for more", "Stopped: the game did not react"},
        {   // 1 French
            "Quantité : {1}", "Acheté : {1} sur {2}", "Pas assez d'argent ou de place", "Arrêté : le jeu n'a pas réagi"},
        {   // 2 German
            "Menge: {1}", "Gekauft: {1} von {2}", "Kein Geld oder kein Platz für mehr", "Gestoppt: das Spiel hat nicht reagiert"},
        {   // 3 Italian
            "Quantità: {1}", "Acquistati {1} di {2}", "Niente denaro o spazio per altri", "Fermato: il gioco non ha risposto"},
        {   // 4 Spanish (Spain)
            "Cantidad: {1}", "Comprados: {1} de {2}", "No hay dinero ni espacio para más", "Detenido: el juego no respondió"},
        {   // 5 Portuguese (Brazil)
            "Quantidade: {1}", "Comprados: {1} de {2}", "Sem dinheiro ou espaço para mais", "Parado: o jogo não respondeu"},
        {   // 6 Polish
            "Ilość: {1}", "Kupiono: {1} z {2}", "Brak pieniędzy lub miejsca na więcej", "Zatrzymano: gra nie zareagowała"},
        {   // 7 Russian
            "Количество: {1}", "Куплено: {1} из {2}", "Нет денег или места", "Остановлено: игра не ответила"},
        {   // 8 Korean
            "수량: {1}", "구매함 {1}/{2}", "돈이나 공간이 부족합니다", "중지됨: 게임이 반응하지 않음"},
        {   // 9 Traditional Chinese
            "數量：{1}", "已購買 {1}/{2}", "金錢或空間不足", "已停止：遊戲沒有回應"},
        {   // 10 Japanese
            "数量: {1}", "購入済み {1}/{2}", "所持金か空きが足りません", "中止: ゲームが反応しませんでした"},
        {   // 11 Spanish (Latin America)
            "Cantidad: {1}", "Comprados: {1} de {2}", "No hay dinero ni espacio para más", "Detenido: el juego no respondió"},
        {   // 12 Simplified Chinese
            "数量：{1}", "已购买 {1}/{2}", "金钱或空间不足", "已停止：游戏没有响应"},
    };
    const int l = language >= 0 && language < kLanguages ? language : 0;
    const int m = static_cast<int>(msg);
    return m >= 0 && m < kMsgs ? t[l][m] : "";
}

// Puts the numbers in place of {1} and {2}.
inline std::string Format(const char* pattern, int first, int second = 0) {
    std::string out;
    for (const char* p = pattern; *p; ++p) {
        if (p[0] == '{' && (p[1] == '1' || p[1] == '2') && p[2] == '}') {
            out += std::to_string(p[1] == '1' ? first : second);
            p += 2;
        } else {
            out += *p;
        }
    }
    return out;
}

}  // namespace bb
