# If something goes wrong

| What you see | What to do |
|---|---|
| `DanaRun` is not in the list | Choose the category with the name of the card. On a card of your own, check that `DANARUN.PRC` is in `/PALM/LAUNCHER/` |
| You tap `DanaRun` and return to the list | It did not find `/KERNEL.IMG`. Check its name and that it is not inside a folder |
| `-----` in the center, as soon as it starts | DANAboy could not load the game. See "The game does not load" |
| `-----` in the center, while you play | The emulator stopped with that game. Reset the Dana |
| It loads another game | There is more than one `.gb` file. Leave only one on the two cards |
| The game is slow | It is normal in some games. See "Speed" |
| A direction and a button do not work together | You are using the pen. Use the keyboard |
| The pen presses in the wrong place | Use the keyboard. The pen uses a fixed calibration, which has not been checked on a physical Dana |
| The progress of the game is gone | Games are not saved. See "Quit" |
| Your Palm OS documents are gone | DANAboy erases the memory. Copy them back from the computer |

## The game does not load

Check, in this order:

1. The file ends in `.gb`, not in `.gbc` or `.zip`.
2. It is outside any folder.
3. It is no larger than 704 KB.
4. The card is in FAT16 or FAT32 format.
5. If you copied the game with a Mac, delete the hidden files that macOS adds. They start with `._` and
   DANAboy can take one for the game. In the Terminal:

        dot_clean -m /Volumes/DANABOY

If everything is right, the game may use a cartridge type that is not supported.

## Report a problem

Write in [github.com/SamDelorean/DANAboy/issues](https://github.com/SamDelorean/DANAboy/issues) with the
name of the game, what you see and the version of DANAboy. Do not attach the ROM.
