// IDirectPlay4: multiplayer is not implemented yet. Every method pops its arguments and reports failure so the lobby code
// takes its error path instead of crashing (see MULTIPLAYER.md for the planned UDP/system-link transport).
HACKY_COM_BEGIN(IDirectPlay4, 0)
  eax = 0x80004002u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 1)
  eax = 1;
  esp += 1 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 2)
  eax = 0;
  esp += 1 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 3)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 4)
  eax = 0x80004005u;
  esp += 1 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 5)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 6)
  eax = 0x80004005u;
  esp += 6 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 7)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 8)
  eax = 0x80004005u;
  esp += 2 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 9)
  eax = 0x80004005u;
  esp += 2 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 10)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 11)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 12)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 13)
  eax = 0x80004005u;
  esp += 6 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 14)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 15)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 16)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 17)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 18)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 19)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 20)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 21)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 22)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 23)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 24)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 25)
  eax = 0x80004005u;
  esp += 6 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 26)
  eax = 0x80004005u;
  esp += 6 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 27)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 28)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 29)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 30)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 31)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 32)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 33)
  eax = 0x80004005u;
  esp += 6 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 34)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 35)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 36)
  eax = 0x80004005u;
  esp += 6 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 37)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 38)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 39)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 40)
  eax = 0x80004005u;
  esp += 6 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 41)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 42)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 43)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 44)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 45)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 46)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 47)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 48)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 49)
  eax = 0x80004005u;
  esp += 9 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 50)
  eax = 0x80004005u;
  esp += 5 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 51)
  eax = 0x80004005u;
  esp += 3 * 4;
HACKY_COM_END()
HACKY_COM_BEGIN(IDirectPlay4, 52)
  eax = 0x80004005u;
  esp += 4 * 4;
HACKY_COM_END()
