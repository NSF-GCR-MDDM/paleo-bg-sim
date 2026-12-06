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

      void Print() const override {};
};

#endif