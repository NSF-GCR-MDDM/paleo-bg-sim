#ifndef PALEOSIMTRACKINFORMATION_HH
#define PALEOSIMTRACKINFORMATION_HH

#include "G4VUserTrackInformation.hh"
#include "globals.hh"

// Per-track information for the recoil tree.
// recoilIndex: this track's entry in the current event's recoil tree vectors, -1 if it has none. 
//              Used to point children at their parent and to fill in the end state.
// getTrack: True if this track can use an external track sampler, false for bookkeeping entries which Geant4 transports.
// inTrackCascade: Knocked out elastically by a getTrack heavy, or any secondary from one of these knocked-out particles.
//                 External track samplers handle these, so they are not recorded
class PaleoSimTrackInformation : public G4VUserTrackInformation {
  public:
      PaleoSimTrackInformation() = default;

      G4int recoilIndex = -1;
      G4bool getTrack = false;
      G4bool inTrackCascade = false;
      // leftCrystal: true once this track has left a recoil volume. Its end state is then fixed at that exit
      G4bool leftCrystal = false;

      void Print() const override {};
};
#endif