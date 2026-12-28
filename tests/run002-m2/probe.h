// SPDX-License-Identifier: MIT
#pragma once
enum class Case16 {
	Normal, Before, Client, Long, Desktop, NoService, NoProfile, Shutdown,
	NoReceipt, OldReceipt, BadPixels, Clock, LostOwner, Restore, BeforeLoad,
	Live, AfterLoad, StaleTable, LateReceipt, Duplicate, NoCursor, Handoff, NoPeer, Interrupted, Batch, PackedClient,
	LateSq, LateCsb, DuringRearm,
	ReplaySequence, ReplayNonce, ReplaySequenceNonce, ReplayComplement,
	ReplaySequenceComplement, ReplayNonceComplement, ReplayReceipt,
	BatchSeries, SeriesDuplicate, SeriesLostReply, SeriesClose
};
extern Case16 scenario16;
int m2Client();
void assertHeld(unsigned loadsExpected);
void checkSeriesCleanup(unsigned expected,bool held);
void signalSeriesClose();
inline unsigned replayMask(Case16 c)
{
	return c<Case16::ReplaySequence || c>Case16::ReplayReceipt
		? 0 : unsigned(c)-unsigned(Case16::ReplaySequence)+1;
}
inline bool quarantineCase(Case16 c)
{
	using C=Case16;
	return c==C::Shutdown || c==C::NoReceipt || c==C::OldReceipt || c==C::Clock || c==C::LostOwner
		|| c==C::Restore || c==C::BeforeLoad || c==C::AfterLoad || c==C::StaleTable
		|| c==C::LateReceipt || c==C::Duplicate || c==C::NoCursor;
}
