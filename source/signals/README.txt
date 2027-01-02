Programs that run inside the pretend goggles for  live hdzero, live avatar, live ascent, live openipc, live moonlight.  All ready to use; src/signals/build.sh makes them again.
  pace            plays a signal over and over into a pipe, in the place of a radio (src/pace.c, MIT)
  signal-hdzero   makes a made-up HDZero signal: kp_gen of fpvDROID, unchanged (GPL-2.0, github.com/Auburn/fpvDROID at 61d856a)
  ascent-tx       makes a made-up Ascent (fpvOS) signal     } with code of the fpvOS mod by bkleiner (AGPL-3.0-or-later,
  ascent-rx       the fpvOS mod's own receiver, fed by pipe } github.com/bkleiner/tinkerglass-mod-fpvos at d21180d)
  openipc-tx      makes a made-up OpenIPC signal as Falcon's air side sends it, for the pretend radio (GPL-2.0-only, src/signals/openipc-tx.c,
                  with falcon-link from github.com/djedenn/Tinkerglass-Mod-Falcon at 6511e51, copied to src/signals/falcon-link)
  moonlight-tx    makes a made-up Walksnail Moonlight VTX's signal for the pretend radio (AGPL-3.0-or-later, src/signals/moonlight-tx.c, with a part
                  of github.com/Rockthecasbahh/open-avatar at 234f181, in src/signals/open-avatar; made by build.sh)
  avatar.hevc, ascent.hevc, openipc.hevc   test cards (src/signals/mkcard.sh, mkcard-openipc.sh, MIT)
  avatar-tree.hevc   a Christmas tree filmed with an analog drone, for the made-up Avatar signal of the pretend radio (src/signals/mkclip.sh, MIT)
  moonlight.hevc     the same tree, in the shape a Moonlight VTX sends (src/signals/moonlight-clip.py, MIT)
OpenOFDM and Kookaburra are not in here: they come from your folder "mods" or "files".
