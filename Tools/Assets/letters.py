"""The letters of the texts: how each number stands in our files. A sign that is no letter has a name in braces."""

_LATIN = (
    "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz。、.,!?…−~-()「」\"/:%&·';+°"
    "\0\0\0\0ÀÁÂÃÄÅÆÇÈÉÊËÌÍÎÏÐÑÒÓÔÕÖ¿ØÙÚÛÜÝÞßàáâãäåæçèéêëìíîïðñòóôõö¡øùúûüýþÿ"
)
_LATIN_COUNT = 165
_LATIN_SIGNS = {154: "A", 155: "B", 156: "L", 157: "R", 158: "right", 159: "left", 160: "heart", 161: "registered", 162: "trademark"}

LATIN = {number: "{" + _LATIN_SIGNS[number] + "}" if number in _LATIN_SIGNS else _LATIN[number] if number < len(_LATIN) and _LATIN[number] != "\0" else "{sign " + str(number) + "}"
         for number in range(_LATIN_COUNT)}

# The Japanese version, which the Korean one has added its own letters to. The numbers between the two parts of the last list are commands.
_KANA = (
    "あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわをんゃゅょっがぎぐげござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽぁぃぅぇぉ"
    "アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワヲンャュョッガギグゲゴザジズゼゾダヂヅデドバビブベボパピプペポァィゥェォ"
)
_FIRST_LATIN = 0xAA
_SMALL_LATIN = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz。、.,!?…−~ー()「」\"/:%&·"
_FIRST_KANJI, _FIRST_KANJI_BEHIND_COMMANDS = 0x104, 0x168
_KANJI_BEFORE_COMMANDS = 77
_KANJI = (
    "孫悟空大魔王亀仙人波一二三四五六七星球珠天津飯桃白神龍餃子様下武道会筋斗雲如意棒舞台気力拳超聖水軍老師決勝司鶴者山牛城火年修行元弟技死家出発来助思準備荒野"
    "生金第試合極攻撃強殺予選手両負時間仲入場分月日絶対村旅立地屋父上用塔秘登見捕流戦楽食同門声海長佐占願奥冒険名前話美呪文不黒議残頼広世礼首次小退治変化術弱逃"
    "追待探到着住消教無理放離全部集最後渡悔界却念石字森岩約束降参底洞窟始末飲言動中体命族若毒♥背謀総帥方頃倍将少救何十回相速打反与→←基本個ⒶⒷⓁⓇ弾帽電"
)
_FIRST_HANGUL = 0x200
_HANGUL = (
    "가각간갈감갑갔강같갚개거건걸겁것게겠겨격견결겼계고곡곤곧골곳공과관광괜괴구국군굿굴권귀그근글금급긍기긴길깊까깍깐꺄꺼께꼬꼭꼴꽁꽤꾸끄끈끌끝나난날남났내낸낼냄냈냉냐냘냥너넌널넓넘넣네넷녀년녕노놀놈높놓놔"
    "누눈눌눕뉴느는늘늦니님다닥단달답닷당대더덕던덤덩데뎌도독돈돌동됐되된될두둔둘둥드득든듣들듯디딘따딱때땡떠떤떨떻떼또똑뜨라란람랍랏랐랑래랬략러런럴럼렀렇레렉려력련렵렸령례로록론롱룡류륭르른를름리린릴림링"
    "마막만많말맘맛망맞맨맹맺머먹먼멋멍메멩면명몇모목몰몸못무문물뭐뭔뭘뭣미밍바박밖반받발밥방배버벅번벌법베벼변별볍보복본볼봉봐봤부북분불붙브비빌빛빠빨빼뺏뿐쁜사산살삼상새생샤샥서석선설섯성세센셈셔션셨소속"
    "손송수숙순술숨숲슐스슨슬습승시식신실싫심싶싸쌓써썼쓰씨아악안않알암압앗았앙앞애앴야약얌얍양얕어억얻얼엄업없엇었에엑엥여역연열엽였영예옛오온올옳옴옵옹와완왔왕왜외요용우운울움웁워원위유육으윽은을음응의이"
    "인일잃임입잇있잉자작잖잘잠잡잤장재잭쟁저적전절젊점접정제젠져졌조족좀종죄죠주죽준줄중줘줬쥐즈즐지직진질집짓징짜째쩍쩔쫓차착찬찮참찾처척천청체쳇쳐쳤초촌최추춘출춰층치친칠침칭카캡커컴케켜켰코콜큐크큭큰클"
    "큼키킨킷타탁탄탈탑택터테텐템토통퇴투트튼틀티파판패팬퍼편펼포표푸풀품프피필하학한할함합핫항해했행햐향허험헤헬헷현협혔형호혹혼화확황회후훌훔훗휘휴흐흑흘흠희히힘블랙졸，컬태캐릭"
)
_SIGNS = {"Ⓐ": "{A}", "Ⓑ": "{B}", "Ⓛ": "{L}", "Ⓡ": "{R}", "→": "{right}", "←": "{left}", "♥": "{heart}"}

JAPANESE = {
    **dict(enumerate(_KANA)), **dict(enumerate(_SMALL_LATIN, _FIRST_LATIN)), **dict(enumerate(_KANJI[:_KANJI_BEFORE_COMMANDS], _FIRST_KANJI)),
    **{number: _SIGNS.get(letter, letter) for number, letter in enumerate(_KANJI[_KANJI_BEFORE_COMMANDS:], _FIRST_KANJI_BEHIND_COMMANDS)},
}
KOREAN = JAPANESE | dict(enumerate(_HANGUL, _FIRST_HANGUL))
