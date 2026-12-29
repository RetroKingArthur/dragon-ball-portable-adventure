"""What can end the work early"""


class Problem(Exception):
    """Something that a person has to know. `name` is that of a text in words.py, `values` are what the text needs"""

    def __init__(self, name, **values):
        super().__init__(name, values)
        self.name = name
        self.values = values


class Stopped(Exception):
    """The person wants no more"""
