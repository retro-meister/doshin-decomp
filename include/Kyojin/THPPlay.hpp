#ifndef KYOJIN_THP_PLAY_HPP
#define KYOJIN_THP_PLAY_HPP

#ifdef VERSION_PAL
void playMovie(char* path, int audioTrack);
#else
void playMovie(char* path);
#endif

#endif
