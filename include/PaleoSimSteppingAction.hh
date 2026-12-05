#ifndef PALEOSIMSTEPPINGACTION_HH
#define PALEOSIMSTEPPINGACTION_HH
#include <set>
#include <utility>
#include "G4UserSteppingAction.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4ParticleDefinition.hh"
#include "G4VPhysicalVolume.hh"

#include "PaleoSimMessenger.hh" 
#include "PaleoSimOutputManager.hh" 

class PaleoSimSteppingAction : public G4UserSteppingAction {
public:
    PaleoSimSteppingAction(PaleoSimMessenger& messenger, 
                           PaleoSimOutputManager& manager);
    virtual ~PaleoSimSteppingAction();

    virtual void UserSteppingAction(const G4Step* step) override;
    
private:    
    static std::pair<G4int, G4int> GetNuclearZA(G4int pdg);
    void ClassifyInteraction(PaleoSimOutputManager::InteractionRecord& interaction, G4bool projectileIsLatticeRecoil);

    PaleoSimMessenger& fMessenger;
    PaleoSimOutputManager& fOutputManager;
    
    G4VPhysicalVolume* prevVolume = nullptr;    
    std::set<std::pair<G4int,G4int>> fHostIsotopes;
};

#endif
