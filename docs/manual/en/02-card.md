# Prepare the card

## What you need

- An AlphaSmart Dana, with your documents already copied to a computer.
- An SD card of 2 GB or less. The Dana is older than the larger SDHC cards.
- A computer with an SD card reader.
- Your own game, in a `.gb` file of up to 704 KB. In practice, games of 512 KB or less.

## Download DANAboy

Download `DANABOY_v0.1.1.img.xz` from
[github.com/SamDelorean/DANAboy/releases](https://github.com/SamDelorean/DANAboy/releases/tag/v0.1.1).
It is a complete card: it has DANAboy and DanaRun, the program that starts it from Palm OS. To check
the download, compare its SHA-256 with the one in `SHA256SUMS`.

## Write the card

::: warning
Writing the image erases everything on the SD card. Check that you have chosen the card and not
another disk.
:::

On Windows, macOS or Linux, with [Raspberry Pi Imager](https://www.raspberrypi.com/software/):

1. In the list of systems, choose `Use custom` and the file `DANABOY_v0.1.1.img.xz`. You do not need to
   decompress it.
2. Choose your SD card and write it.

On Linux you can also do it from a terminal. `lsblk` shows the name of the card; put it in place of
`sdX`:

    xz -dk DANABOY_v0.1.1.img.xz
    lsblk
    sudo dd if=DANABOY_v0.1.1.img of=/dev/sdX bs=4M conv=fsync

The card is now called `DANABOY` and shows 64 MB, whatever its real size.

## Add your game

Copy your `.gb` file to the card, outside any folder. Leave only one game: DANAboy loads the first one
it finds and has no menu to choose another.

To change games, put the card back in the computer, delete the `.gb` file and copy the new one.

## Use a card of your own

If you prefer not to erase a card, use one in FAT16 or FAT32 format and copy these files:

| File from the release | Where it goes on the card |
|---|---|
| `danaboy-v0.1.1.bin` | `/KERNEL.IMG` (change its name) |
| `danarun.prc`, inside `danarun-with-source.zip` | `/PALM/LAUNCHER/DANARUN.PRC` |
| Your game | In the root, with the ending `.gb` |

The game can also go alone on a second card, in the other slot of the Dana.
