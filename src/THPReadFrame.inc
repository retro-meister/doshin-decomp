static void ReadFrameAsync()
{
	if (SimpleControl.dvdError == 0 && SimpleControl.loading == 1) {
		if (SimpleControl.frameNumber > SimpleControl.header.numFrames - 1) {
			if (SimpleControl.loop == 1) {
				SimpleControl.frameNumber = 0;
				SimpleControl.readOffset = SimpleControl.header.movieDataOffset;
				SimpleControl.readSize = SimpleControl.header.firstFrameSize;
			} else {
				return;
			}
		}
		SimpleControl.dvdReading = 1;
		if (DVDReadAsyncPrio(&SimpleControl.file, SimpleControl.readBuffers[SimpleControl.writeIndex].data, SimpleControl.readSize, SimpleControl.readOffset, __THPSimpleDVDCallback, 2) != 1) {
			SimpleControl.dvdReading = 0;
			SimpleControl.dvdError = 1;
		}
	}
}
