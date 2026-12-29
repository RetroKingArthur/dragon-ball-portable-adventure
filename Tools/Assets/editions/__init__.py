"""The four ROMs of the game that are known. The first ones are preferred for what they all have, so the game plays as the USA version when that is among them."""
from editions.edition import Edition
from editions.europe import EUROPE
from editions.japan import JAPAN
from editions.korea import KOREA

USA = Edition("USA", "1338584d8cfa57402603197e65d2e2ff0184d24f", ("en",), speaks="english", music="usa")
ALL = (USA, EUROPE, JAPAN, KOREA)


def of(sha1):
    return next((edition for edition in ALL if edition.sha1 == sha1), None)
