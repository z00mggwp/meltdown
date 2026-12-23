> **Note:** This project is no longer actively developed. The code and releases stay available.

# meltdown

[![CI](https://github.com/z00mggwp/meltdown/actions/workflows/ci.yml/badge.svg)](https://github.com/z00mggwp/meltdown/actions/workflows/ci.yml)

Three minutes alone with a reactor, in your terminal. The one before you left early, and a goblin wants your fuses.

```text
  M E L T D O W N      1:42 left in your shift      9.6 MWh

  Heat     ██████████████·······|········  421 °C
  Pressure ████████████████████····|·····  112 bar
  Water    83 %     City 512 of 600 MW     Mayor grumpy
  heat            ▃▃▃▃▄▄▅▅▅▄▄▃▃▃▄▄▄▅▅▄▄▄▄

  Rods     a  0  1  2 [3] 4  5  6  7  8  9  q  in: less heat
  Pump     s  0  1  2  3  4  5  6 [7] 8  9  w  cools the core
  Turbine  d  0  1  2  3  4  5  6  7 [8] 9  e  steam to power

  !! A GOBLIN HAS THE FUSE   hit SPACE  ####------

  Small green feet run away.
  Everybody makes tea. The city wants more.
```

Too hot, and the core melts. Too much steam, and the lid leaves. Too careful, and the city sits in the dark and fires you.

With [Scoop](https://scoop.sh):

```
scoop bucket add z00 https://github.com/z00mggwp/scoop-bucket
scoop install z00/meltdown
```

## Play

Download it for Windows or Linux from [Releases](https://github.com/z00mggwp/meltdown/releases/latest), or build it anywhere with a C compiler:

```sh
git clone https://github.com/z00mggwp/meltdown && cd meltdown && make && ./meltdown
```

| Keys | |
| --- | --- |
| `q` `a` | control rods in and out. More in means less heat |
| `w` `s` | pump. It cools the core, and that makes steam |
| `e` `d` | turbine. It takes the steam and makes power |
| `space` | repairs what breaks. Hit it fast: after 12 seconds it gets worse |
| `p` `x` | pause, leave |

At the end you get a shift number. `meltdown --seed 4711` plays the same shift again, so you can find out who is better. `meltdown --demo` shows somebody calm.

**A tip:** more pump makes more steam. If the pressure climbs, open the turbine before you cool harder.

## Is it real?

A little. Hot fuel reacts less, water carries the heat, steam pushes the turbine. Real reactors have hundreds of people, slower numbers and fewer goblins.

The game has no libraries, needs about 40 kB, and reads and writes no files. In CI, a calm player plays 500 shifts and has to survive most of them, while an empty control room must not.

## Contributing

New troubles are welcome, see [CONTRIBUTING.md](CONTRIBUTING.md). MIT license.
