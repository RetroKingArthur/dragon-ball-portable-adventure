"""All texts that a person reads. Another language is another dictionary with the same names; what it leaves out is shown in English."""

ENGLISH = {
    "title": "Advanced Adventure Setup",
    "intro": "Installs the game and fills it with the pictures, music and levels of your own ROM. With several versions of it, the game can change between all of their languages. The ROMs are only read and stay as they are.",
    "roms": "Your ROMs: one is enough",
    "where": "Install on",
    "on_computer": "This computer",
    "on_psp": "A PSP",
    "add_roms": "Add ROMs…",
    "remove": "Remove",
    "brings": "{languages}. {voices} voices. {music} music",
    "content": "The game will have: {languages}. Voices: {voices}. Music: {music}.",
    "name_usa": "USA",
    "name_europe": "Europe",
    "name_japan": "Japan",
    "name_korea": "Korea",
    "choose_out": "Choose…",
    "choose_rom_title": "Choose your ROMs, one or several",
    "choose_out_title": "Choose the memory stick of the PSP",
    "kind_rom": "Game Boy Advance ROM",
    "kind_all": "All files",
    "install": "Install",
    "update": "Update",
    "uninstall": "Uninstall",
    "cancel": "Cancel",
    "ready_first": "Add your ROM, then press Install.",
    "ready": "This takes about a minute.",
    "ready_update": "The game is there. Update brings it to this version; its data can stay, so no ROM is needed.",
    "ready_again": "The game is there. Add your ROMs to update it, or to choose other languages.",
    "ready_psp": "The game goes to the memory stick, and the menu of the PSP gets pictures and music from your ROM. This takes about a minute.",
    "choose_stick": "Connect the PSP (Settings, USB Connection) or put its memory stick into the computer. Then choose the stick.",
    "added": "Added: {editions}.",
    "not_added": "Not added",
    "removed": "Taken off the list: {edition}. The file stays where it is.",
    "cancelling": "Stopping…",
    "stopped": "Stopped. Nothing was left behind.",
    "done": "The game is installed",
    "done_psp": "The game is on the PSP",
    "ask_uninstall": "Remove Advanced Adventure?",
    "ask_uninstall_more": "The game, its data and its shortcuts are removed. Your ROMs stay.",
    "saved_too": "Also remove my saved games and settings",
    "uninstalled": "The game is removed",
    "saved_stay": "Your saved games and settings are still there: {path}",
    "saved_stay_psp": "Your saved games and settings are still on the memory stick.",
    "nothing_stays": "Your saved games and settings are removed too.",
    "find_mac": "It is in the folder {path}. This program is not needed any more: keep it only to update or uninstall.",
    "find": "It is on your desktop and in the menu of your programs. This program is not needed any more: keep it only to update or uninstall.",
    "find_folder": "Not every shortcut could be made. The game is here: {path}",
    "find_psp": "End the USB connection. On the PSP: Game, Memory Stick.",
    "failed": "That did not work",

    # What is being done
    "step_rom": "Checking the ROMs",
    "step_convert": "Reading the ROMs: {part}",
    "step_compare": "Comparing with the ROM",
    "step_pack": "Packing everything into one file",
    "step_dress": "Pictures and music for the menu of the PSP",
    "step_put": "Putting the file in its place",
    "step_install": "Installing the game",
    "part_pictures": "pictures",
    "part_fights": "fights",
    "part_sounds": "songs and sounds",
    "part_sprites": "figures",
    "part_tables": "lists",
    "part_texts": "texts",
    "part_scenes": "scenes",
    "part_levels": "levels",
    "part_music": "music",
    "part_voices": "the other voices",
    "part_other_music": "the other music",

    # As the converter calls them
    "language_en": "English",
    "language_fr": "French",
    "language_de": "German",
    "language_es": "Spanish",
    "language_it": "Italian",
    "language_ja": "Japanese",
    "language_ko": "Korean",
    "voices_english": "English",
    "voices_japanese": "Japanese",
    "music_usa": "USA",
    "music_japan": "Japanese",

    # What can go wrong
    "no_rom_chosen": "Add your ROM first.",
    "rom_missing": "There is no file {path}.",
    "rom_is_folder": "{path} is a folder. Choose the ROM itself, a file that mostly ends in .gba.",
    "rom_unreadable": "{path} cannot be read: {why}.",
    "rom_is_archive": "This is a packed file (zip, 7z or rar). Unpack it first and choose the .gba file that is in it.",
    "rom_is_data": "This is a finished dragonball.data, not a ROM.",
    "rom_twice": "The {edition} version is already on the list.",
    "rom_changed": "This is the {edition} version, but not an unchanged copy: it is damaged, cut or patched. An unchanged one has the SHA-1 {sha1}.",
    "rom_other": "This is not a ROM of the game. The right ones have {size} bytes, this file has {found}.",
    "no_stick_chosen": "Choose the memory stick of the PSP first.",
    "no_stick": "{path} is not the memory stick of a PSP: there is no folder PSP on it.",
    "other_game": "{path} belongs to another program. Move it away first.",
    "game_runs": "The game cannot be changed now. Close it and try again.",
    "not_installed": "Nothing can be written to {path}: {why}.",
    "not_there": "The game is not installed there.",
    "out_no_folder": "There is no folder {path}.",
    "out_is_rom": "The data would replace one of your ROMs. Choose another place for it.",
    "out_unwritable": "Nothing can be written to {path}: {why}. Choose another folder.",
    "no_space": "There is not enough free space in {path}. {needed} MB are needed.",
    "parts_missing": "A part of this program is missing ({part}). Download it again.",
    "packer_failed": "The data could not be packed: {why}",
    "unexpected": "Something went wrong that nobody has thought of: {why}",

    # The command line
    "help": "Installs the game with the data from your own ROMs: the USA, Europe, Japan or Korea version, or several of them for all of their languages. Without any option a window opens.",
    "help_file": "ROMs that the window shall begin with",
    "help_rom": "your ROM; installs the game without a window. Give it several times for several versions",
    "help_out": "only makes the data, as this file or in this folder, and installs nothing",
    "help_selftest": "only checks that this program is complete, without a ROM",
    "help_psp": "the memory stick of a PSP: installs there instead of on this computer; with --uninstall removes the game from there",
    "help_uninstall": "removes the game; saved games and settings stay",
    "help_saved_too": "with --uninstall: removes them too",
    "out_needs_rom": "give a --rom, or --uninstall",
    "selftest_good": "The setup is complete: {what}",
    "written": "{path} is ready.",
}

LANGUAGES = {"en": ENGLISH}
_chosen = LANGUAGES["en"]


def say(name, **values):
    text = _chosen.get(name) or ENGLISH[name]
    return text.format(**values)


def say_step(step):
    """`step`: its name; or "convert" and what the converter does: a part of the game's data, or "language" and its code"""
    name, _, part = step.partition(" ")
    if part == "compare":
        return say("step_compare")
    return say(f"step_{name}", part=_say_part(part))


def _say_part(part):
    kind, _, language = part.partition(" ")
    return say(f"language_{language}") if language else say(f"part_{kind}") if kind else ""


def _say_all(kind, names):
    return ", ".join(say(f"{kind}_{name}") for name in names)


def say_edition(edition):
    return say(f"name_{edition.name.lower()}")


def say_brings(edition):
    """What a version of the game adds"""
    return say("brings", languages=_say_all("language", edition.languages), voices=_say_all("voices", [edition.speaks]), music=_say_all("music", [edition.music]))


def say_content(roms):
    return say("content", languages=_say_all("language", roms.languages()), voices=_say_all("voices", roms.voices()), music=_say_all("music", roms.music()))


def say_problem(problem):
    return say(problem.name, **problem.values)
