#include "Video.h"
#include "Async/ParallelFor.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"
THIRD_PARTY_INCLUDES_START
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <codecapi.h>
THIRD_PARTY_INCLUDES_END

bool FVideo::Pruefe(int32 Ergebnis, const TCHAR* Wobei) { if (Ergebnis >= 0) return true; if (Fehler.IsEmpty()) Fehler = FString::Printf(TEXT("%s: 0x%08X"), Wobei, uint32(Ergebnis)); bGut = false; return false; }
bool FVideo::Auf(const FString& Datei, int32 B, int32 H, int32 JeSekunde, int32 MBit)
{
	Breite = B; Hoehe = H; Rate = JeSekunde; const FString Pfad = FPaths::ConvertRelativePathToFull(Datei).Replace(TEXT("/"), TEXT("\\")); IFileManager::Get().MakeDirectory(*FPaths::GetPath(Datei), true); bGut = true;
	if (!Pruefe(MFStartup(MF_VERSION, MFSTARTUP_LITE), TEXT("Start"))) return false;
	IMFAttributes* A = nullptr; IMFMediaType *VA = nullptr, *VE = nullptr, *TA = nullptr, *TE = nullptr; MFCreateAttributes(&A, 2); A->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING, TRUE);
	Pruefe(MFCreateSinkWriterFromURL(*Pfad, nullptr, A, &Schreiber), TEXT("Datei")); MFCreateMediaType(&VA); MFCreateMediaType(&VE); MFCreateMediaType(&TA); MFCreateMediaType(&TE);
	for (IMFMediaType* T : {VA, VE})
	{
		T->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video); T->SetUINT32(MF_MT_INTERLACE_MODE, MFVideoInterlace_Progressive); MFSetAttributeSize(T, MF_MT_FRAME_SIZE, B, H); MFSetAttributeRatio(T, MF_MT_FRAME_RATE, JeSekunde, 1); MFSetAttributeRatio(T, MF_MT_PIXEL_ASPECT_RATIO, 1, 1);
		T->SetUINT32(MF_MT_YUV_MATRIX, MFVideoTransferMatrix_BT709); T->SetUINT32(MF_MT_VIDEO_PRIMARIES, MFVideoPrimaries_BT709); T->SetUINT32(MF_MT_TRANSFER_FUNCTION, MFVideoTransFunc_709); T->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE, MFNominalRange_16_235);
	}
	VA->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_H264); VA->SetUINT32(MF_MT_AVG_BITRATE, uint32(MBit) * 1000000u); VA->SetUINT32(MF_MT_MPEG2_PROFILE, eAVEncH264VProfile_High); VE->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12); VE->SetUINT32(MF_MT_DEFAULT_STRIDE, uint32(B));
	for (IMFMediaType* T : {TA, TE}) { T->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio); T->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16); T->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, 48000); T->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, 2); }
	TA->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC); TA->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 24000); TE->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM); TE->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, 4); TE->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, 192000);
	if (bGut && Pruefe(Schreiber->AddStream(VA, &SpurBild), TEXT("Bildspur")) && Pruefe(Schreiber->SetInputMediaType(SpurBild, VE, nullptr), TEXT("Bildformat")) && Pruefe(Schreiber->AddStream(TA, &SpurTon), TEXT("Tonspur")) && Pruefe(Schreiber->SetInputMediaType(SpurTon, TE, nullptr), TEXT("Tonformat"))) Pruefe(Schreiber->BeginWriting(), TEXT("Beginn"));
	for (IUnknown* U : {static_cast<IUnknown*>(A), static_cast<IUnknown*>(VA), static_cast<IUnknown*>(VE), static_cast<IUnknown*>(TA), static_cast<IUnknown*>(TE)}) if (U) U->Release();
	return bGut;
}
void FVideo::Schreibe(uint32 Spur, const void* Daten, uint32 Bytes, int64 Zeit, int64 Dauer)
{
	IMFMediaBuffer* P = nullptr; IMFSample* S = nullptr; if (!Pruefe(MFCreateMemoryBuffer(Bytes, &P), TEXT("Speicher"))) return; BYTE* Z = nullptr;
	if (Pruefe(P->Lock(&Z, nullptr, nullptr), TEXT("Puffer"))) { FMemory::Memcpy(Z, Daten, Bytes); P->Unlock(); P->SetCurrentLength(Bytes); if (Pruefe(MFCreateSample(&S), TEXT("Probe"))) { S->AddBuffer(P); S->SetSampleTime(Zeit); S->SetSampleDuration(Dauer); Pruefe(Schreiber->WriteSample(Spur, S), TEXT("Schreiben")); S->Release(); } } P->Release();
}
void FVideo::Bild(const TArray<FColor>& P)
{
	if (!bGut || P.Num() < Breite * Hoehe) return; const int32 B = Breite, H = Hoehe; Farben.SetNumUninitialized(B * H * 3 / 2);
	// Helligkeit je Punkt, Farbe je vier Punkte (BT.709)
	ParallelFor(H / 2, [&](int32 J)
	{
		for (int32 K = 0; K < 2; K++) { const FColor* Q = P.GetData() + (J * 2 + K) * B; uint8* Z = Farben.GetData() + (J * 2 + K) * B; for (int32 X = 0; X < B; X++) Z[X] = uint8(16.5f + .18259f * Q[X].R + .61423f * Q[X].G + .06201f * Q[X].B); }
		const FColor *O = P.GetData() + J * 2 * B, *U = O + B; uint8* Z = Farben.GetData() + B * H + J * B;
		for (int32 X = 0; X < B; X += 2) { const float R = (O[X].R + O[X + 1].R + U[X].R + U[X + 1].R) * .25f, G = (O[X].G + O[X + 1].G + U[X].G + U[X + 1].G) * .25f, Bl = (O[X].B + O[X + 1].B + U[X].B + U[X + 1].B) * .25f; Z[X] = uint8(FMath::Clamp(128.5f - .10064f * R - .33857f * G + .43922f * Bl, 16.f, 240.f)); Z[X + 1] = uint8(FMath::Clamp(128.5f + .43922f * R - .39894f * G - .04027f * Bl, 16.f, 240.f)); }
	});
	const int64 A = Bilder * 10000000 / Rate, E = (Bilder + 1) * 10000000 / Rate; Bilder++; Schreibe(SpurBild, Farben.GetData(), Farben.Num(), A, E - A);
}
void FVideo::Ton(const int16* P, int32 N) { if (!bGut) return; const int64 A = Proben * 10000000 / 48000, E = (Proben + N) * 10000000 / 48000; Proben += N; Schreibe(SpurTon, P, uint32(N) * 4, A, E - A); }
bool FVideo::Zu() { if (!Schreiber) return bGut; if (bGut) Pruefe(Schreiber->Finalize(), TEXT("Abschluss")); Schreiber->Release(); Schreiber = nullptr; MFShutdown(); return bGut; }
#include "Windows/HideWindowsPlatformTypes.h"
#else
bool FVideo::Pruefe(int32, const TCHAR*) { return false; } bool FVideo::Auf(const FString&, int32, int32, int32, int32) { Fehler = TEXT("Nur unter Windows"); return false; } void FVideo::Schreibe(uint32, const void*, uint32, int64, int64) {} void FVideo::Bild(const TArray<FColor>&) {} void FVideo::Ton(const int16*, int32) {} bool FVideo::Zu() { return false; }
#endif
