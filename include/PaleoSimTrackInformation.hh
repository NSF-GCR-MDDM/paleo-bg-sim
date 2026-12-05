#ifndef PALEOSIMTRACKINFORMATION_HH
#define PALEOSIMTRACKINFORMATION_HH

#include "G4VUserTrackInformation.hh"
#include "globals.hh"

//Per-track information for recoil recording
class PaleoSimTrackInformation : public G4VUserTrackInformation {
  public:
      PaleoSimTrackInformation() = default;

      //Index into staged particle records
      G4int particleIndex = -1;

      //Identified displaced lattice nucleus or continuation of one
      G4bool isLatticeRecoil = false;

      //Legacy fields
      //Remove after updating the stepping action
      G4int recoilIndex = -1;
      G4bool getTrack = false;
      G4bool isHost = false;

      void Print() const override {};
};

#endif