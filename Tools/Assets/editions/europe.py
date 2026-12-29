"""The European version: English, French, German, Spanish and Italian."""
from editions.edition import FIRST_NEW_ANIMATION, Animations, Edition
from places import PICTURE_NAMES

# From this address of the USA version on: how much further things lie
_SHIFTS = (
    (0x0811855C, 0xBFC), (0x08756178, 0xDFCF4), (0x0879F5F4, 0xE3980), (0x0882186C, 0xE267C),
    (0x0882323C, 0xE20C8), (0x08823448, 0xE20D4), (0x08A3F190, 0xF11E4), (0x08A40F20, 0xF62BC),
    (0x08A4E33C, 0xF62C4), (0x08A63788, 0x137C3C), (0x08A638F0, 0x13818C), (0x08A63B2C, 0x13822C),
    (0x08A63B6C, 0x13821C), (0x08A63C70, 0x13830C), (0x08A63F04, 0x13894C), (0x08A63F54, 0x1389EC),
    (0x08A64328, 0x138CC8), (0x08A64470, 0x138CCA), (0x08A64476, 0x138CD2), (0x08A64484, 0x138CD8),
    (0x08A644E8, 0x138E18), (0x08A6481C, 0x1392C8), (0x08A65028, 0x139598), (0x08A6517C, 0x1399F8),
    (0x08A652CD, 0x139EA8), (0x08A65328, 0x139FE8), (0x08A6547C, 0x13A538), (0x08A65490, 0x13A588),
    (0x08A65E44, 0x13B168), (0x08A65FBC, 0x13B47C), (0x08A66130, 0x13B5CC), (0x08A66FB4, 0x13B68C),
    (0x08A67080, 0x13B71C), (0x08A67254, 0x13B724), (0x08A672CC, 0x13B7A4), (0x08D2BD24, 0x147D68),
    (0x08D2C034, 0x147D88), (0x08D2C070, 0x147E08), (0x08D2C0F0, 0x147E3C), (0x08D2C140, 0x147F04),
    (0x08D38480, 0x14805C), (0x08D38548, 0x14830C),
)
# What each language has of its own: the address in the USA version, then those for French, German, Spanish and Italian
_OWN = (
    (0x08A3B8F4, 0x08B21284, 0x08B24EE0, 0x08B2C918, 0x08B28A7C),  # STATUS_PICTURES.status/ready
    (0x08A3C214, 0x08B21C04, 0x08B257E0, 0x08B2D2D8, 0x08B2941C),  # STATUS_PICTURES.status/ready
    (0x08A3C304, 0x08B21CF4, 0x08B258D0, 0x08B2D3C8, 0x08B2950C),  # STATUS_PICTURES.status/go
    (0x08A3C864, 0x08B22234, 0x08B25F70, 0x08B2D9A8, 0x08B29B6C),  # STATUS_PICTURES.status/go
    (0x08A3C954, 0x08B22324, 0x08B26060, 0x08B2DA98, 0x08B29C5C),  # STATUS_PICTURES.status/go-right
    (0x08A3CF74, 0x08B229C4, 0x08B267A0, 0x08B2E278, 0x08B2A31C),  # STATUS_PICTURES.status/go-right
    (0x08A3D064, 0x08B22AB4, 0x08B26890, 0x08B2E368, 0x08B2A40C),  # STATUS_PICTURES.status/go-left
    (0x08A3D664, 0x08B23134, 0x08B27050, 0x08B2EB68, 0x08B2AAEC),  # STATUS_PICTURES.status/go-left
    (0x08A3D754, 0x08B23224, 0x08B27140, 0x08B2EC58, 0x08B2ABDC),  # STATUS_PICTURES.status/area-clear
    (0x08A3E474, 0x08B23E64, 0x08B27DE0, 0x08B2F7F8, 0x08B2B87C),  # STATUS_PICTURES.status/area-clear
    (0x08A3E564, 0x08B23F54, 0x08B27ED0, 0x08B2F8E8, 0x08B2B96C),  # STATUS_PICTURES.status/time-up
    (0x08A3EE84, 0x08B24BB4, 0x08B28770, 0x08B30068, 0x08B2C5EC),  # STATUS_PICTURES.status/time-up
    (0x08A3EF74, 0x08B24CA4, 0x08B28860, 0x08B30158, 0x08B2C6DC),  # STATUS_PICTURES.status/hits
    (0x08A3F154, 0x08B24E84, 0x08B28A20, 0x08B30338, 0x08B2C8BC),  # STATUS_PICTURES.status/hits
    (0x08A3FE68, 0x08B32124, 0x08B3313C, 0x08B3522C, 0x08B34174),  # PAUSE_BOX.frame_tiles
    (0x08A3FFC8, 0x08B32284, 0x08B3329C, 0x08B3538C, 0x08B342D4),  # PAUSE_BOX.frame
    (0x08A40034, 0x08B322F0, 0x08B33308, 0x08B353F8, 0x08B34340),  # PAUSE_BOX.word_tiles
    (0x08A40334, 0x08B32530, 0x08B33568, 0x08B35658, 0x08B34560),  # PAUSE_BOX.words
    (0x08A403A8, 0x08B325A4, 0x08B335DC, 0x08B356CC, 0x08B345D4),  # STATUS_PICTURES.status/found
    (0x08A40788, 0x08B32964, 0x08B339BC, 0x08B35A6C, 0x08B34974),  # STATUS_PICTURES.status/found
    (0x08A40844, 0x08B32A20, 0x08B33A78, 0x08B35B28, 0x08B34A30),  # STATUS_PICTURES.pause/question
    (0x08A40E24, 0x08B33020, 0x08B34058, 0x08B36088, 0x08B35110),  # STATUS_PICTURES.pause/question
    (0x08A4E338, 0x08B445F8, 0x08B445F6, 0x08B445FA, 0x08B445FC),  # OPENING.own_picture
    (0x08A63788, 0x08B9B66C, 0x08B9B518, 0x08B9B7C0, 0x08B9B914),  # MENUS.main-menu.sprites
    (0x08A63AC8, 0x08B9BCA4, 0x08B9BC7C, 0x08B9BCCC, 0x08B9BCF4),  # MENUS.title.sprites
    (0x08A63B6C, 0x08B9BE00, 0x08B9BDC4, 0x08B9BE3C, 0x08B9BE78),  # MENUS.link.sprites
    (0x08A63D60, 0x08B9C38C, 0x08B9C1FC, 0x08B9C51C, 0x08B9C6AC),  # MENUS.boxes.sprites
    (0x08A6426C, 0x08B9CDC0, 0x08B9CD0C, 0x08B9CE74, 0x08B9CF28),  # MENUS.options.sprites
    (0x08A64484, 0x08B9D1FC, 0x08B9D1AC, 0x08B9D24C, 0x08B9D29C),  # MENUS.versus.sprites
    (0x08A646D4, 0x08B9D744, 0x08B9D618, 0x08B9D870, 0x08B9D99C),  # MENUS.fighter-choice.sprites
    (0x08A64F60, 0x08B9E390, 0x08B9E2DC, 0x08B9E444, 0x08B9E4F8),  # FIGHTERS.sprites.name
    (0x08A65050, 0x08B9E818, 0x08B9E700, 0x08B9E930, 0x08B9EA48),  # MENUS.health.sprites
    (0x08A6517C, 0x08B9EDCC, 0x08B9ECA0, 0x08B9EEF8, 0x08B9F024),  # MENUS.fight-options.sprites
    (0x08A652D8, 0x08B9F220, 0x08B9F1D0, 0x08B9F270, 0x08B9F2C0),  # MENUS.collection.sprites
    (0x08A65328, 0x08B9F5B8, 0x08B9F464, 0x08B9F70C, 0x08B9F860),  # MENUS.level-status.sprites
    (0x08A6547C, 0x08B9F9DC, 0x08B9F9C8, 0x08B9F9F0, 0x08B9FA04),  # MENUS.collection-pages.sprites
    (0x08A65B38, 0x08BA06B0, 0x08BA03B8, 0x08BA09A8, 0x08BA0CA0),  # MENUS.save-slots.sprites
    (0x08A660C4, 0x08BA15E8, 0x08BA1594, 0x08BA163C, 0x08BA1690),  # WORLD_MAP.names
    (0x08A66F34, 0x08BA2560, 0x08BA2530, 0x08BA2590, 0x08BA25C0),  # SMALL_GAMES.catch-korin.words
    (0x08A6705C, 0x08BA2730, 0x08BA270C, 0x08BA2754, 0x08BA2778),  # SMALL_GAMES.rock-crushing.words
    (0x08A6727C, 0x08BA29E0, 0x08BA29C0, 0x08BA2A00, 0x08BA2A20),  # GAME_OVER.words
    (0x08D2BFF6, 0x08E73D7E, 0x08E73D7E, 0x08E73D7E, 0x08E73D7E),  # FIGHT_PAUSE_MENU
    (0x08D2C034, 0x08E73DDC, 0x08E73DFC, 0x08E73E3C, 0x08E73E1C),  # FIGHT_PAUSE_MENU
    (0x08D2C0A2, 0x08E73EDC, 0x08E73EDC, 0x08E73EDC, 0x08E73EDC),  # FIGHT_PAUSE_QUESTION
    (0x08D2C0F0, 0x08E73F5E, 0x08E73F90, 0x08E73FF4, 0x08E73FC2),  # FIGHT_PAUSE_QUESTION
    (0x08D2C140, 0x08E74070, 0x08E7409C, 0x08E740F4, 0x08E740C8),  # FIGHT_BARS.name_widths
    (0x08D3840C, 0x08E80366, 0x08E803BC, 0x08E80412, 0x08E80468),  # FIGHT_EFFECTS
    (0x08D38480, 0x08E80588, 0x08E80634, 0x08E806E0, 0x08E8078C),  # FIGHT_EFFECTS
)
# Its animations: the USA version has the same in the same order; behind some of them stand those of the other languages
_ENGLISH_ONLY = (33, 166, 182, 185, 193, 194, 201, 202, 203, 204, 205, 207, 209, 210, 211, 212, 213)
_NAMES = {"en": 63, "fr": 64, "de": 65, "es": 66, "it": 67}  # the names in the fights, which the USA version has in all five languages too
_SCORES = (188, 189)  # in these two lie together
_PLACES = {"de": 0, "fr": 1, "es": 2, "it": 3}
_COUNT = 214


def _animations(language):
    """What belongs to the others is left out. The names in the fights take the number of the English ones, because the program asks for them by number."""
    numbers = []

    def add(english, others):
        """`others`: whose the ones behind the English ones are, in the order of the ROM"""
        numbers.extend(english)
        for place in others:
            here = len(numbers)
            numbers.append(FIRST_NEW_ANIMATION + here if _PLACES.get(language) == place else None)

    for number in range(_COUNT):
        if number in _ENGLISH_ONLY:
            add([number], range(4))
        elif number == _SCORES[0]:
            add(_SCORES, [place for place in range(4) for _ in _SCORES])
        elif number not in _SCORES:
            numbers.append(number)
    for of_names, number in _NAMES.items():
        numbers[numbers.index(number)] = _NAMES["en"] if of_names == language else None
    return Animations(numbers)


def _pictures(language):
    """The word RESULT for each language, and other notices at the start"""
    result, others, legal, partner, banpresto = 116, range(117, 121), 122, 123, 124
    names = {number: name for number, name in PICTURE_NAMES.items() if number not in (result, *range(117, 122))}
    names[121] = PICTURE_NAMES[117]
    names |= {legal: "logos/legal", partner: "logos/partner", banpresto: "logos/banpresto"}
    names[result if language == "en" else others[_PLACES[language]]] = PICTURE_NAMES[result]
    return names


def _add_language_line(view):
    """OPTION has one line more, so its lines stand elsewhere. No program asks for those places."""
    options = view.MENUS["options"]
    address = options["sprites"][0][0]
    options["sprites"] = [(address, {"title": 2, "hand": 1, "collection": 1, "sound_test": 1, "language": 1, "erase": 1, "buttons": 2})]
    options["places"] = {}


_LANGUAGES = {"en": 2, "de": 3, "fr": 4, "es": 5, "it": 6}  # and their numbers in the ROM
EUROPE = Edition(
    "Europe", "e49ae836b14f84dc8cd817bf912fcdce82d8a587", ("en", "fr", "de", "es", "it"), _SHIFTS,
    own={language: {row[0]: row[place] for row in _OWN} for place, language in enumerate(("fr", "de", "es", "it"), 1)},
    animations=_animations,
    changes={"ANIMATION_COUNT": 290, "LOGO_COUNT": 3},
    own_changes={language: {"PICTURE_NAMES": _pictures(language), "TEXT_LANGUAGE": number} for language, number in _LANGUAGES.items()},
    adapt=_add_language_line,
    music="usa",
)
