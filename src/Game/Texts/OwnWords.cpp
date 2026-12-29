#include "Game/Texts/OwnWords.hpp"

#include <algorithm>
#include <array>

namespace game {
namespace {

// To correct something, change it here. Only capitals, digits and . , : / < > ? ¿ ' + - and the accents of these languages have letters. In Japanese and Korean
// it can be written with what the original's texts have in these languages; a letter that they lack stays empty.
struct Words {
    std::string_view english, french, german, spanish, italian, japanese, korean;
};
constexpr std::array all{
    // The options
    Words{"SOUND TEST", "TEST DES SONS", "SOUNDTEST", "PRUEBA DE SONIDO", "TEST AUDIO", "サウンドテスト", "사운드 테스트"},
    Words{"COLLECTION", "COLLECTION", "SAMMLUNG", "COLECCIÓN", "COLLEZIONE", "コレクション", "수집품"},
    Words{"LANGUAGE", "LANGUE", "SPRACHE", "IDIOMA", "LINGUA", "言語", "언어"},
    Words{"VOICES", "VOIX", "STIMMEN", "VOCES", "VOCI", "ボイス", "음성"},
    Words{"ENGLISH", "ANGLAIS", "ENGLISCH", "INGLÉS", "INGLESE", "えいご", "영어"},
    Words{"JAPANESE", "JAPONAIS", "JAPANISCH", "JAPONÉS", "GIAPPONESE", "日本語", "일본어"},
    Words{"MUSIC", "MUSIQUE", "MUSIK", "MÚSICA", "MUSICA", "おんがく", "음악"},
    Words{"USA", "USA", "USA", "EE.UU.", "USA", "アメリカ", "미국"},
    Words{"JAPAN", "JAPON", "JAPAN", "JAPÓN", "GIAPPONE", "日本", "일본"},
    Words{"FULL SCREEN", "PLEIN ÉCRAN", "VOLLBILD", "PANTALLA COMPLETA", "SCHERMO INTERO", "フルスクリーン", "전체 화면"},
    Words{"ON", "OUI", "AN", "SÍ", "SÌ", "オン", "온"},
    Words{"OFF", "NON", "AUS", "NO", "NO", "オフ", "오프"},
    Words{"ASPECT RATIO", "FORMAT", "BILDFORMAT", "FORMATO", "FORMATO", "サイズ", "화면 크기"},
    Words{"PIXEL 1:1", "PIXEL 1:1", "PIXEL 1:1", "PÍXEL 1:1", "PIXEL 1:1", "ピクセル1:1", "1:1"},
    Words{"ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINAL", "ORIGINALE", "オリジナル", "원본"},
    Words{"STRETCHED", "ÉTIRÉ", "GESTRECKT", "ESTIRADO", "ALLARGATO", "ワイド", "넓게"},
    Words{"CRISP", "NET", "SCHARF", "NÍTIDO", "NITIDO", "くっきり", "선명하게"},
    Words{"BORDERS", "BORDS", "RAND", "BORDES", "BORDI", "まわり", "테두리"},
    Words{"BLACK", "NOIR", "SCHWARZ", "NEGRO", "NERO", "くろ", "블랙"},
    Words{"GLOW", "HALO", "SCHEIN", "BRILLO", "ALONE", "ひかり", "빛"},
    Words{"FILTER", "FILTRE", "FILTER", "FILTRO", "FILTRO", "フィルター", "필터"},
    Words{"CONTROLS", "COMMANDES", "STEUERUNG", "CONTROLES", "CONTROLLI", "そうさ", "조작"},
    Words{"AUTOMATIC", "AUTOMATIQUE", "AUTOMATISCH", "AUTOMÁTICO", "AUTOMATICO", "じどう", "자동"},
    Words{"KEYBOARD", "CLAVIER", "TASTATUR", "TECLADO", "TASTIERA", "キーボード", "키보드"},
    Words{"CONTROLLER", "MANETTE", "CONTROLLER", "MANDO", "CONTROLLER", "コントローラー", "패드"},
    Words{"BUTTONS", "BOUTONS", "TASTEN", "BOTONES", "TASTI", "ボタン", "버튼"},
    Words{"ERASE SAVE DATA", "EFFACER SAUVEGARDE", "SPIELSTAND LÖSCHEN", "BORRAR PARTIDA", "CANCELLA DATI", "セーブデータをけす", "저장 지우기"},

    // The page of the buttons
    Words{"JUMP", "SAUT", "SPRUNG", "SALTO", "SALTO", "ジャンプ", "점프"},
    Words{"ATTACK", "ATTAQUE", "ANGRIFF", "ATAQUE", "ATTACCO", "攻撃", "공격"},
    Words{"GUARD", "GARDE", "DECKUNG", "GUARDIA", "GUARDIA", "ガード", "가드"},
    Words{"CHARGE", "CHARGE", "AUFLADEN", "CARGA", "CARICA", "気ため", "기 모음"},
    Words{"STATUS", "ÉTAT", "STATUS", "ESTADO", "STATO", "のうりょく", "상태"},
    Words{"PAUSE", "PAUSE", "PAUSE", "PAUSA", "PAUSA", "ポーズ", "정지"},
    Words{"PRESS A BUTTON", "QUEL BOUTON ?", "TASTE DRÜCKEN", "PULSA UN BOTÓN", "PREMI UN TASTO", "ボタンをおして", "버튼을 누르세요"},
    Words{"DEFAULTS", "PAR DÉFAUT", "STANDARD", "POR DEFECTO", "PREDEFINITI", "さいしょにもどす", "처음대로"},

    // To leave
    Words{"QUIT", "QUITTER", "BEENDEN", "SALIR", "ESCI", "おわる", "끝내기"},
    Words{"QUIT THE GAME?", "QUITTER LE JEU ?", "SPIEL BEENDEN?", "¿SALIR DEL JUEGO?", "USCIRE DAL GIOCO?", "おわりますか?", "게임을 끝낼까요?"},
    Words{"NO", "NON", "NEIN", "NO", "NO", "いいえ", "아니오"},
    Words{"YES", "OUI", "JA", "SÍ", "SÌ", "はい", "예"},
    Words{"BOTH LEAVE THE\nFIGHT. OKAY?", "QUITTER À DEUX\nLE COMBAT ?", "BEIDE VERLASSEN\nDEN KAMPF?", "¿DEJAR LOS DOS\nEL COMBATE?", "LASCIATE IN DUE\nLA LOTTA?",
          "ふたりとも\nおわりますか?", "둘 다 시합을\n그만할까요?"},

    // The network: to choose a way to another player
    Words{"FIGHT ANOTHER PLAYER", "COMBATTRE UN AUTRE JOUEUR", "GEGEN ANDERE SPIELEN", "LUCHA CONTRA OTRO JUGADOR", "SFIDA UN ALTRO GIOCATORE", "ほかのひととたたかう", "다른 사람과 대결"},
    Words{"AD HOC", "AD HOC", "AD HOC", "AD HOC", "AD HOC", "アドホック", "애드혹"},
    Words{"SAME NETWORK", "MÊME RÉSEAU", "GLEICHES NETZWERK", "MISMA RED", "STESSA RETE", "おなじネットワーク", "같은 네트워크"},
    Words{"IP ADDRESS", "ADRESSE IP", "IP-ADRESSE", "DIRECCIÓN IP", "INDIRIZZO IP", "IPアドレス", "IP 주소"},
    Words{"NO NETWORK HERE", "PAS DE RÉSEAU ICI", "HIER IST KEIN NETZWERK", "AQUÍ NO HAY RED", "NESSUNA RETE QUI", "ネットワークなし", "네트워크 없음"},
    Words{"OPEN A GAME", "OUVRIR UNE PARTIE", "SPIEL ERÖFFNEN", "ABRIR PARTIDA", "APRI UNA PARTITA", "ゲームをひらく", "게임 열기"},
    Words{"JOIN A GAME", "REJOINDRE UNE PARTIE", "SPIEL BEITRETEN", "UNIRSE A UNA PARTIDA", "UNISCITI A UNA PARTITA", "ゲームにはいる", "게임 들어가기"},
    Words{"OTHER CONNECTION", "AUTRE CONNEXION", "ANDERE VERBINDUNG", "OTRA CONEXIÓN", "ALTRA CONNESSIONE", "ほかのせつぞく", "다른 연결"},
    Words{"CONNECTION", "CONNEXION", "VERBINDUNG", "CONEXIÓN", "CONNESSIONE", "せつぞく", "연결"},
    Words{"OPEN GAMES", "PARTIES OUVERTES", "OFFENE SPIELE", "PARTIDAS ABIERTAS", "PARTITE APERTE", "ひらいているゲーム", "열린 게임"},
    Words{"SEARCHING", "RECHERCHE", "SUCHE", "BUSCANDO", "RICERCA", "さがしています", "찾는 중"},
    Words{"OTHER VERSION", "AUTRE VERSION", "ANDERE VERSION", "OTRA VERSIÓN", "ALTRA VERSIONE", "ちがうバージョン", "다른 버전"},
    Words{"ADDRESS OF THE OTHER", "ADRESSE DE L'AUTRE JOUEUR", "ADRESSE DES ANDEREN", "DIRECCIÓN DEL OTRO", "INDIRIZZO DELL'ALTRO", "あいてのアドレス", "상대 주소"},
    Words{"DELETE", "EFFACER", "LÖSCHEN", "BORRAR", "CANCELLA", "けす", "지우기"},
    Words{"JOIN", "REJOINDRE", "BEITRETEN", "UNIRSE", "ENTRA", "はいる", "들어가기"},
    Words{"FOUR NUMBERS WITH DOTS", "QUATRE NOMBRES ET DES POINTS", "VIER ZAHLEN MIT PUNKTEN", "CUATRO NÚMEROS CON PUNTOS", "QUATTRO NUMERI CON PUNTI", "4つのすうじとピリオド", "수 네 개와 점 세 개"},

    // To wait for him
    Words{"NO ADDRESS", "PAS D'ADRESSE", "KEINE ADRESSE", "SIN DIRECCIÓN", "NESSUN INDIRIZZO", "アドレスなし", "주소 없음"},
    Words{"HOME", "MAISON", "ZU HAUSE", "CASA", "CASA", "いえ", "집"},
    Words{"INTERNET", "INTERNET", "INTERNET", "INTERNET", "INTERNET", "インターネット", "인터넷"},
    Words{"ASKING", "DEMANDE EN COURS", "WIRD GEFRAGT", "CONSULTANDO", "IN CORSO", "かくにん", "확인 중"},
    Words{"NOT OPEN", "FERMÉ", "NICHT OFFEN", "CERRADO", "CHIUSO", "ひらいていません", "안 열림"},
    Words{"INTERNET PORT", "PORT INTERNET", "INTERNET-PORT", "PUERTO DE INTERNET", "PORTA INTERNET", "インターネットポート", "인터넷 포트"},
    Words{"UDP PORT", "PORT UDP", "UDP-PORT", "PUERTO UDP", "PORTA UDP", "UDPポート", "UDP 포트"},
    Words{"ASKING FOR A PLACE", "DEMANDE D'UNE PLACE", "PLATZ WIRD ANGEFRAGT", "PIDIENDO SITIO", "RICHIESTA DI UN POSTO", "さんかをたのんでいます", "참가 요청 중"},
    Words{"CONNECTING", "CONNEXION", "VERBINDUNG", "CONECTANDO", "CONNESSIONE", "せつぞくちゅう", "연결 중"},
    Words{"YOUR GAME IS OPEN", "VOTRE PARTIE EST OUVERTE", "DEIN SPIEL IST OFFEN", "TU PARTIDA ESTÁ ABIERTA", "LA TUA PARTITA È APERTA", "ゲームをひらきました", "게임을 열었습니다"},
    Words{"AS", "SOUS LE NOM", "ALS", "COMO", "COME", "なまえ", "이름"},
    Words{"WAITING", "ATTENTE", "WARTEN", "ESPERANDO", "ATTESA", "まっています", "기다리는 중"},
    Words{"LOBBY", "SALON", "LOBBY", "SALA", "SALA", "ロビー", "대기실"},
    Words{"READY", "PRÊT", "BEREIT", "LISTO", "PRONTO", "じゅんびOK", "준비 끝"},
    Words{"NOT READY", "PAS PRÊT", "NICHT BEREIT", "NO LISTO", "NON PRONTO", "じゅんびちゅう", "준비 중"},
    Words{"NOT READY YET", "PAS ENCORE PRÊT", "DOCH NOCH NICHT", "AÚN NO", "NON ANCORA", "まだ", "아직"},
    Words{"DELAY", "DÉLAI", "VERZÖGERUNG", "RETARDO", "RITARDO", "おくれ", "지연"},
    Words{"GOOD", "BON", "GUT", "BUENO", "BUONO", "よい", "빠름"},
    Words{"FAIR", "MOYEN", "MITTEL", "REGULAR", "DISCRETO", "ふつう", "보통"},
    Words{"SLOW", "LENT", "LANGSAM", "LENTO", "LENTO", "おそい", "느림"},
    Words{"LEAVE", "QUITTER", "VERLASSEN", "SALIR", "ESCI", "ぬける", "나가기"},

    // Why there is no other player any more
    Words{"THE NETWORK IS CLOSED", "LE RÉSEAU EST FERMÉ", "DAS NETZWERK IST AUS", "LA RED ESTÁ CERRADA", "LA RETE È CHIUSA", "ネットワークをとじました", "네트워크가 끝났습니다"},
    Words{"THE OTHER PLAYER\nHAS LEFT", "L'AUTRE JOUEUR\nEST PARTI", "DER ANDERE SPIELER\nIST GEGANGEN", "EL OTRO JUGADOR\nSE HA IDO", "L'ALTRO GIOCATORE\nÈ USCITO",
          "あいてが\nいなくなりました", "상대가\n나갔습니다"},
    Words{"THE CONNECTION IS LOST", "CONNEXION PERDUE", "VERBINDUNG VERLOREN", "CONEXIÓN PERDIDA", "CONNESSIONE PERSA", "せつぞくがきれました", "연결이 사라졌습니다"},
    Words{"THE TWO GAMES HAVE NOT\nSTAYED THE SAME", "LES DEUX JEUX\nNE CONCORDENT PLUS", "DIE BEIDEN SPIELE SIND\nNICHT MEHR GLEICH", "LAS DOS PARTIDAS\nYA NO COINCIDEN",
          "LE DUE PARTITE\nNON COINCIDONO PIÙ", "ふたつのゲームが\nずれてしまいました", "두 게임이\n서로 달라졌습니다"},
    Words{"NO ANSWER.\nIS THE GAME OPEN?", "PAS DE RÉPONSE.\nLA PARTIE EST-ELLE OUVERTE ?", "KEINE ANTWORT.\nIST DAS SPIEL OFFEN?", "SIN RESPUESTA.\n¿ESTÁ ABIERTA LA PARTIDA?",
          "NESSUNA RISPOSTA.\nLA PARTITA È APERTA?", "こたえがありません。\nゲームはひらいていますか?", "대답이 없습니다.\n게임이 열려 있습니까?"},
    Words{"THE OTHER PLAYER HAS\nANOTHER VERSION", "L'AUTRE JOUEUR A\nUNE AUTRE VERSION", "DER ANDERE SPIELER HAT\nEINE ANDERE VERSION", "EL OTRO JUGADOR TIENE\nOTRA VERSIÓN",
          "L'ALTRO GIOCATORE HA\nUN'ALTRA VERSIONE", "あいてのバージョンが\nちがいます", "상대와 버전이\n서로 달라요"},
    Words{"SOMEBODY ELSE\nPLAYS THERE ALREADY", "QUELQU'UN D'AUTRE\nY JOUE DÉJÀ", "DORT SPIELT SCHON\nJEMAND ANDERES", "OTRA PERSONA YA\nESTÁ JUGANDO AHÍ", "QUALCUN ALTRO\nSTA GIÀ GIOCANDO",
          "もうほかのひとが\nあそんでいます", "이미 다른 사람이\n하고 있습니다"},
    Words{"NOBODY WAS FOUND", "AUCUN JOUEUR TROUVÉ", "NIEMAND GEFUNDEN", "NO SE ENCONTRÓ A NADIE", "NESSUNO TROVATO", "だれもみつかりません", "아무도 없습니다"},
    Words{"NO NETWORK:", "PAS DE RÉSEAU :", "KEIN NETZWERK:", "SIN RED:", "NESSUNA RETE:", "ネットワークエラー:", "네트워크 에러:"},
    Words{"THE SYSTEM HAS NONE", "LE SYSTÈME N'EN A PAS", "DAS SYSTEM HAT KEINS", "EL SISTEMA NO TIENE", "IL SISTEMA NON NE HA", "つかえません", "사용할 수 없습니다"},
    Words{"THE PORT IS IN USE", "LE PORT EST OCCUPÉ", "DER PORT IST BELEGT", "EL PUERTO ESTÁ EN USO", "LA PORTA È IN USO", "ポートはつかわれています", "포트가 사용 중입니다"},
    Words{"THE PORT CANNOT BE USED", "LE PORT EST INUTILISABLE", "DER PORT GEHT NICHT", "EL PUERTO NO SE PUEDE USAR", "LA PORTA NON È UTILIZZABILE", "ポートがつかえません", "포트를 사용할 수 없습니다"},
    Words{"AD HOC DOES NOT START", "AD HOC NE DÉMARRE PAS", "AD HOC STARTET NICHT", "AD HOC NO SE INICIA", "AD HOC NON SI AVVIA", "アドホックがはじまりません", "애드혹을 시작할 수 없습니다"},
    Words{"AD HOC GIVES NO ANSWER", "AD HOC NE RÉPOND PAS", "AD HOC ANTWORTET NICHT", "AD HOC NO RESPONDE", "AD HOC NON RISPONDE", "アドホックのこたえなし", "애드혹 대답이 없습니다"},
    Words{"THE WLAN SWITCH IS OFF", "LE WLAN EST ÉTEINT", "DER WLAN-SCHALTER IST AUS", "EL WLAN ESTÁ APAGADO", "IL WLAN È SPENTO", "WLANスイッチがオフです", "WLAN이 꺼져 있습니다"},
    Words{"NOT ENOUGH MEMORY", "PAS ASSEZ DE MÉMOIRE", "ZU WENIG SPEICHER", "NO HAY MEMORIA SUFICIENTE", "MEMORIA INSUFFICIENTE", "メモリーがたりません", "메모리가 모자랍니다"},
    Words{"WLAN DOES NOT START", "LE WLAN NE DÉMARRE PAS", "DAS WLAN STARTET NICHT", "EL WLAN NO SE INICIA", "IL WLAN NON SI AVVIA", "WLANがはじまりません", "WLAN을 시작할 수 없습니다"},
    Words{"NO CONNECTION IS SAVED", "AUCUNE CONNEXION CONNUE", "KEINE VERBINDUNG BEKANNT", "NO HAY CONEXIÓN GUARDADA", "NESSUNA CONNESSIONE NOTA", "せつぞくがありません", "저장된 연결이 없습니다"},
    Words{"THE ROUTER DOES NOT ANSWER", "LE ROUTEUR NE RÉPOND PAS", "DER ROUTER ANTWORTET NICHT", "EL ROUTER NO RESPONDE", "IL ROUTER NON RISPONDE", "ルーターのこたえなし", "라우터 대답이 없습니다"},

    // Over the picture, in the letters of the machine: no Japanese and no Korean
    Words{"LOADING", "CHARGEMENT", "LADEN", "CARGANDO", "CARICAMENTO", {}, {}},
    Words{"NOT SAVED: IS THERE STILL ROOM?\nTRYING AGAIN", "NON SAUVEGARDÉ : MÉMOIRE PLEINE ?\nNOUVEL ESSAI", "NICHT GESPEICHERT: IST NOCH PLATZ?\nNEUER VERSUCH",
          "NO SE HA GUARDADO: ¿QUEDA ESPACIO?\nSE INTENTA DE NUEVO", "NON SALVATO: C'È ANCORA SPAZIO?\nNUOVO TENTATIVO", {}, {}},
    Words{"WAITING FOR THE OTHER PLAYER", "EN ATTENTE DE L'AUTRE JOUEUR", "WARTEN AUF DEN ANDEREN SPIELER", "ESPERANDO AL OTRO JUGADOR", "IN ATTESA DELL'ALTRO GIOCATORE", {}, {}},
    Words{"THE SAVED GAMES CANNOT BE READ:\nTHEY ARE PUT ASIDE, ALL IS NEW", "SAUVEGARDES ILLISIBLES :\nMISES DE CÔTÉ, TOUT RECOMMENCE", "SPIELSTÄNDE NICHT LESBAR:\nSIE LIEGEN BEISEITE, ALLES IST NEU",
          "NO SE PUEDEN LEER LAS PARTIDAS:\nSE APARTAN Y TODO ES NUEVO", "I SALVATAGGI NON SI LEGGONO:\nMESSI DA PARTE, TUTTO È NUOVO", {}, {}},
    Words{"THE SAVED GAMES WERE DAMAGED:\nTHOSE FROM BEFORE ARE USED", "SAUVEGARDES ENDOMMAGÉES :\nLES PRÉCÉDENTES SONT UTILISÉES", "SPIELSTÄNDE BESCHÄDIGT:\nDIE VORIGEN WERDEN BENUTZT",
          "PARTIDAS GUARDADAS DAÑADAS:\nSE USAN LAS ANTERIORES", "SALVATAGGI DANNEGGIATI:\nSI USANO I PRECEDENTI", {}, {}},
};

struct Language {
    std::string_view code;
    std::string_view name;
    std::string_view Words::*words;
};
constexpr std::array languages{
    Language{"en", "ENGLISH", &Words::english}, Language{"fr", "FRANÇAIS", &Words::french},  Language{"de", "DEUTSCH", &Words::german},  Language{"es", "ESPAÑOL", &Words::spanish},
    Language{"it", "ITALIANO", &Words::italian}, Language{"ja", "日本語", &Words::japanese}, Language{"ko", "한국어", &Words::korean},
};

struct Accent {
    std::string_view letter;
    std::string_view plain;
};
constexpr std::array accents{Accent{"À", "A"}, Accent{"Á", "A"}, Accent{"Ä", "AE"}, Accent{"Ç", "C"}, Accent{"È", "E"}, Accent{"É", "E"}, Accent{"Ê", "E"}, Accent{"Í", "I"}, Accent{"Ì", "I"},
                             Accent{"Ñ", "N"}, Accent{"Ó", "O"}, Accent{"Ô", "O"}, Accent{"Ö", "OE"}, Accent{"Ú", "U"}, Accent{"Ù", "U"}, Accent{"Ü", "UE"}, Accent{"¿", ""}};

}  // namespace

std::string_view OwnWords::operator()(std::string_view english) const {
    const auto words = std::ranges::find(all, english, &Words::english);
    const auto language = std::ranges::find(languages, language_, &Language::code);
    if (words == all.end() || language == languages.end()) return english;
    const std::string_view found = (*words).*(language->words);
    return found.empty() ? english : found;
}

std::string OwnWords::plain(std::string_view english) const {
    std::string text((*this)(english));
    for (const auto& [letter, plain] : accents)
        for (std::size_t at = 0; (at = text.find(letter, at)) != std::string::npos; at += plain.size()) text.replace(at, letter.size(), plain);
    const bool is_written = std::ranges::all_of(text, [](char letter) { return static_cast<unsigned char>(letter) < 0x80; });
    return is_written ? text : std::string(english);
}

std::string_view OwnWords::name_of_language(std::string_view language) {
    const auto found = std::ranges::find(languages, language, &Language::code);
    return found == languages.end() ? language : found->name;
}

}  // namespace game
