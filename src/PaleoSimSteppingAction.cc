#include "PaleoSimSteppingAction.hh"
#include "G4Event.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4ParticleDefinition.hh"
#include "G4UnitsTable.hh"
#include "G4EventManager.hh"
#include "G4VProcess.hh"
#include "PaleoSimUserEventInformation.hh"
#include "PaleoSimEventAction.hh"
#include "PaleoSimTrackInformation.hh"

PaleoSimSteppingAction::PaleoSimSteppingAction(PaleoSimMessenger& messenger, 
                                               PaleoSimOutputManager& manager)
    : fMessenger(messenger), fOutputManager(manager) 
{}

PaleoSimSteppingAction::~PaleoSimSteppingAction() {}

void PaleoSimSteppingAction::UserSteppingAction(const G4Step* step) {

            
    const G4Track* track = step->GetTrack();
    const G4StepPoint* preStepPoint = step->GetPreStepPoint();
    const G4VPhysicalVolume* preStepVolume = preStepPoint->GetPhysicalVolume();
    const G4StepPoint* postStepPoint = step->GetPostStepPoint();
    const G4VPhysicalVolume* postStepVolume = postStepPoint->GetPhysicalVolume();

    //If first track in step, reset prevVolume--this is the prev step point of the previous step
    if (track->GetCurrentStepNumber() == 1) {
        prevVolume = nullptr;
    }

    G4ParticleDefinition* particleDef = track->GetDefinition(); //incident particle

    auto* event = G4EventManager::GetEventManager()->GetConstCurrentEvent();
    G4int eventID = event->GetEventID();

    auto* info = dynamic_cast<const PaleoSimUserEventInformation*>(event->GetUserInformation());

    //////////////
    // MIN TREE //
    //////////////
    if (fMessenger.GetMINTreeStatus()) {
        if ((fMessenger.GetSourceType()=="meiHimeMuonGenerator") || (fMessenger.GetSourceType()=="muteGenerator")) { 
            G4int trackID = track->GetTrackID();
            G4int parentID = track->GetParentID();
            G4int particlePDG = particleDef->GetPDGEncoding();

            //Add event ID
            fOutputManager.PushMINEventID(eventID);

            // Check for secondary neutrons and tally zenith angle (in radians) and
            // increment multiplicity.
            auto secondaries = step->GetSecondaryInCurrentStep();
            for (const auto& sec : *secondaries) {
                G4int secPDGCode = sec->GetParticleDefinition()->GetPDGEncoding();
                if (secPDGCode == 2112) {
                    // Zenith angle:
                    G4ThreeVector muDir = info->primaryDirection;
                    G4ThreeVector neutronDir = sec->GetMomentumDirection();
                    fOutputManager.PushMINEventAngleRelMuon(neutronDir.angle(muDir));

                    // Multiplicity:
                    fOutputManager.IncrementMINEventMultiplicity();

                    // Energy:
                    G4double MINKinE = sec->GetKineticEnergy();
                    fOutputManager.PushMINEventEnergy(MINKinE);

                    // Distance from muon track:
                    G4ThreeVector muPos = info->primaryGenerationPosition;
                    G4ThreeVector MINPos = sec->GetPosition();
                    G4ThreeVector MINDisplacement = MINPos - muPos;
                    G4double MINDistToTrack = (MINDisplacement.cross(muDir)).mag();
                    fOutputManager.PushMINEventDistanceToMuonTrack(MINDistToTrack);
                }
            }
        }
    }

    ////////////////////////
    // NEUTRON TALLY TREE //
    ////////////////////////
    //Updated based on https://geant4.web.cern.ch/documentation/dev/faq_html/FAQ/tracksAndSteps.html
    //
    if (fMessenger.GetNeutronTallyTreeStatus()) {
        // Check if the particle is a neutron
        if (particleDef->GetPDGEncoding() == 2112) {
            
            if (!preStepVolume || !postStepVolume) return;  // Safety check for particles leaving the world volume

            //This means particle just entered a cell
            if (preStepPoint->GetStepStatus() == fGeomBoundary) {

                //Get the name of the current volume
                const G4TouchableHandle& preStepTouch = preStepPoint->GetTouchableHandle();
                const G4VPhysicalVolume* volume = preStepTouch->GetVolume();
                const G4String& name = volume->GetName();

                //Get our list of volumes to check if we should track this particle
                const auto& tallyVolumes = fMessenger.GetNeutronTallyTreeVolumes();

                //See if we should track this particle
                if (std::find(tallyVolumes.begin(), tallyVolumes.end(), name) != tallyVolumes.end()) {

                    //If so, get the volume number, and push that to the tree
                    PaleoSimVolumeDefinition* vol = fMessenger.GetVolumeByName(name);
                    fOutputManager.PushNeutronTallyVolumeNumber(vol->volumeNumber);

                    //Push the event ID 
                    fOutputManager.PushNeutronTallyEventID(eventID);

                    G4double energy = preStepPoint->GetKineticEnergy();
                    fOutputManager.PushNeutronTallyEventEntryEnergy(energy);

                    G4ThreeVector position = preStepPoint->GetPosition();
                    fOutputManager.PushNeutronTallyEventEntryX(position.x());
                    fOutputManager.PushNeutronTallyEventEntryY(position.y());
                    fOutputManager.PushNeutronTallyEventEntryZ(position.z());

                    G4ThreeVector momentumDirection = preStepPoint->GetMomentumDirection();
                    fOutputManager.PushNeutronTallyEventEntryU(momentumDirection.x());
                    fOutputManager.PushNeutronTallyEventEntryV(momentumDirection.y());
                    fOutputManager.PushNeutronTallyEventEntryW(momentumDirection.z());

                    if (prevVolume) {
                        const G4String& prevName = prevVolume->GetName();
                        //TODO check not null
                        PaleoSimVolumeDefinition* prevVol = fMessenger.GetVolumeByName(prevName);
                        fOutputManager.PushPrevNeutronTallyVolumeNumber(prevVol->volumeNumber);
                    }
                    else {
                        fOutputManager.PushPrevNeutronTallyVolumeNumber(-1); //To avoid de-syncing
                    }

                    // Zenith angle:
                    if ((fMessenger.GetSourceType()=="meiHimeMuonGenerator") || (fMessenger.GetSourceType()=="muteGenerator")) { 
                        const G4ThreeVector& muDir = info->primaryDirection;
                        const G4ThreeVector& neutronDir = preStepPoint->GetMomentumDirection();
                        fOutputManager.PushNeutronTallyEventAngleRelMuon(neutronDir.angle(muDir));

                        // Distance from muon track:
                        const G4ThreeVector& muPos = info->primaryGenerationPosition;
                        const G4ThreeVector& displacement = position - muPos;
                        const G4double& distToTrack = (displacement.cross(muDir)).mag();
                        fOutputManager.PushNeutronTallyEventDistanceToMuonTrack(distToTrack);
                    }
                    fOutputManager.IncrementNeutronTallyEventMultiplicity();
                }
            }
        }
    }

    //////////////////////////
    // SECONDARY CAPTURE TREE //
    //////////////////////////
    if (fMessenger.GetSecondaryCaptureTreeStatus()) {
        const G4int& particlePDG = particleDef->GetPDGEncoding();

        if (!postStepVolume) return;  // Safety check for particles leaving the world volume
        
        // Check if particle is heavier than an electron
        if (particleDef->GetPDGMass() > 0.511*MeV) {

            //Check if it enters the volume (pre-step point is on the boundary)
            if (preStepPoint->GetStepStatus() == fGeomBoundary) {
                // Get the capture volumes
                const auto& captureVolumes = fMessenger.GetSecondaryCaptureTreeVolumes();

                // Get volume names and check if we need to capture this particle
                const G4String& prevVolName = preStepVolume->GetName();
                const G4String& curVolName = postStepVolume->GetName();
                G4ThreeVector momentumDirection = preStepPoint->GetMomentumDirection();

                // TODO: Currently using two volumes to define boundary, need to modify to accommodate capturing at the top surface of any volume
                if ((std::find(captureVolumes.begin(), captureVolumes.end(), prevVolName) != captureVolumes.end()) &&
                    (std::find(captureVolumes.begin(), captureVolumes.end(), curVolName) != captureVolumes.end()) &&
                    (momentumDirection.z() < 0)) {
                        // Push eventID
                        fOutputManager.PushSecondaryCaptureEventID(eventID);
                        fOutputManager.PushSecondaryCaptureEventEntryPDG(particlePDG);

                        G4double energy = preStepPoint->GetKineticEnergy();
                        fOutputManager.PushSecondaryCaptureEventEntryEnergy(energy);

                        G4ThreeVector position = preStepPoint->GetPosition();
                        fOutputManager.PushSecondaryCaptureEventEntryX(position.x());
                        fOutputManager.PushSecondaryCaptureEventEntryY(position.y());
                        fOutputManager.PushSecondaryCaptureEventEntryZ(position.z());

                        fOutputManager.PushSecondaryCaptureEventEntryU(momentumDirection.x());
                        fOutputManager.PushSecondaryCaptureEventEntryV(momentumDirection.y());
                        fOutputManager.PushSecondaryCaptureEventEntryW(momentumDirection.z());

                        // To read starting depth
                        G4ThreeVector startingPos = track->GetVertexPosition();
                        fOutputManager.PushSecondaryCaptureEventCreationZ(startingPos.z());
                }
            }
        }
    }

    /////////////////
    // RECOIL TREE //
    /////////////////
    //Check whether we are recording nuclear recoils
    if (fMessenger.GetRecoilTreeStatus()) {

        //If the post-step volume is undefined, the particle left the word during the step.
        if (!postStepVolume) return;

        //Check whether the pre-step volume is in one of the recoil volumes we're tracking
        G4String preStepVolumeName = preStepVolume->GetName();
        const auto& recoilVolumes = fMessenger.GetRecoilTreeVolumes();
        if (std::find(recoilVolumes.begin(), recoilVolumes.end(), preStepVolumeName) != recoilVolumes.end()) {
            
            /*
            //Commented for now. Ultimately we want a separate tree to track the recorded energy
            /////////////////
            //Deal with ERs//
            /////////////////
            G4double emEnergy = step->GetTotalEnergyDeposit();
            G4int pdgCode = track->GetParticleDefinition()->GetPDGEncoding();
            if ((emEnergy > 0) && (std::abs(pdgCode) <= 2112)) {
                const G4ThreeVector& position  = 0.5*(preStepPoint->GetPosition() + postStepPoint->GetPosition());
                G4double ERTime = 0.5*(preStepPoint->GetGlobalTime()+ postStepPoint->GetGlobalTime());
                const G4ThreeVector& momentumDirection = track->GetMomentumDirection();
        
                PaleoSimVolumeDefinition* vol = fMessenger.GetVolumeByName(preStepVolumeName);
                fOutputManager.PushRecoilVolumeNumber(vol->volumeNumber);

                fOutputManager.PushRecoilEventID(eventID);
                fOutputManager.PushRecoilEventPDG(11);
                fOutputManager.PushRecoilEventParentPDG(pdgCode);
                fOutputManager.PushRecoilEventEnergy(emEnergy);
                fOutputManager.PushRecoilEventTime(ERTime);
                fOutputManager.PushRecoilEventCode(-1); //TODO
                fOutputManager.PushRecoilEventX(position.x());
                fOutputManager.PushRecoilEventY(position.y());
                fOutputManager.PushRecoilEventZ(position.z());
                fOutputManager.PushRecoilEventU(momentumDirection.x());
                fOutputManager.PushRecoilEventV(momentumDirection.y());
                fOutputManager.PushRecoilEventW(momentumDirection.z());
                fOutputManager.IncrementNRecoils();
            */

            /////////////////
            //Deal with NRs//
            /////////////////
            //NOTE: WARNING: NR recoil is KE of NR, NOT DEPOSITED. These are different if the ion ranges out, but we 
            //are using TRIM or some other track-based code for simulating actual tracks and handling ranging out.
            //Record primaries as recoiling daughters if radiogenicSource is used
            if (fMessenger.GetSourceType() == "radiogenicSource") {
                G4int parentPdg = track->GetParticleDefinition()->GetPDGEncoding();
                
                // We only need to record the first injected primary
                if (track->GetParentID() == 0 && track->GetCurrentStepNumber() == 1 && parentPdg >= 1000010010) {
                    G4String trackVolumeName = track->GetVolume()->GetName();
                    PaleoSimVolumeDefinition* vol = fMessenger.GetVolumeByName(trackVolumeName); 

                    const G4ThreeVector& position = preStepPoint->GetPosition();
                    const G4ThreeVector& momentumDirection = preStepPoint->GetMomentumDirection();
                    G4double energy = preStepPoint->GetKineticEnergy();
                    G4double NRTime = preStepPoint->GetGlobalTime();
                    G4int recoilClusterSize = info->recoilsInCluster;

                    fOutputManager.PushRecoilVolumeNumber(vol->volumeNumber);
                    fOutputManager.PushRecoilEventID(eventID);
                    fOutputManager.PushRecoilEventPDG(parentPdg);
                    fOutputManager.PushRecoilEventParentPDG(0);
                    fOutputManager.PushRecoilEventEnergy(energy);
                    fOutputManager.PushRecoilEventTime(NRTime);
                    fOutputManager.PushRecoilEventX(position.x());
                    fOutputManager.PushRecoilEventY(position.y());
                    fOutputManager.PushRecoilEventZ(position.z());
                    fOutputManager.PushRecoilEventU(momentumDirection.x());
                    fOutputManager.PushRecoilEventV(momentumDirection.y());
                    fOutputManager.PushRecoilEventW(momentumDirection.z());
                    fOutputManager.IncrementNRecoils();
                    fOutputManager.PushRecoilClusterSize(recoilClusterSize);

                    // Mark this recoil as handed to external transporter
                    auto* info = new PaleoSimTrackInformation();
                    info->externallyTransported = true;
                    const_cast<G4Track*>(track)->SetUserInformation(info);
                }

            }

            //Get the secondaries
            auto secondaries = step->GetSecondaryInCurrentStep();
            if (secondaries) {
                
                //Get the parent particle, and the volume we were in pre-step
                G4int parentPdg = track->GetParticleDefinition()->GetPDGEncoding();
                PaleoSimVolumeDefinition* vol = fMessenger.GetVolumeByName(preStepVolumeName); 
                //Each track now has a flag that is set to indicate whether we have added it to the recoil tree
                //If we have, we should not treat the secondaries it generates as new tracks
                auto* parentInfo = dynamic_cast<PaleoSimTrackInformation*>(track->GetUserInformation());
                //Set it the PaleoSimTrackInformation exists and the parent was externally transported
                G4bool parentExternallyTransported = parentInfo && parentInfo->externallyTransported;

                //Loop through secondaries
                for (const auto& sec : *secondaries) {

                    //Get the PDG code of the secondary. If it's abs. value is less than/equal to a neutron, skip it. 
                    G4int pdgCode = sec->GetParticleDefinition()->GetPDGEncoding(); //NR target nucleus

                    if (std::abs(pdgCode) <= 2112) continue; 

                    //If we handed the parent of this particle to an external recoil code, we won't store the secondaries.
                    //The exception to this is heavy secondaries produced from radioactive decays. We'd like both the 
                    //recoil of the radioactive nuclei, and the heavy produced secondaries. 
                    const G4VProcess* proc = sec->GetCreatorProcess();
                    if (parentExternallyTransported) {
                        if ((proc) && (proc)->GetProcessType() != fDecay) {
                            auto* info = new PaleoSimTrackInformation();
                            //We aren't recording this. We set it as externally-tracked to avoid skipping it
                            //and then tracking tertiaries
                            info->externallyTransported = true;
                            const_cast<G4Track*>(sec)->SetUserInformation(info);
                            continue;
                        }
                    }

                    //So decays and PKAs should be set here
                    const G4ThreeVector& position = sec->GetPosition();
                    const G4ThreeVector& momentumDirection = sec->GetMomentumDirection();
                    G4double energy = sec->GetKineticEnergy();
                    G4double NRTime = sec->GetGlobalTime();
                    G4int recoilClusterSize = 1;
                    if (fMessenger.GetSourceType() == "radiogenicSource" && info) {
                        recoilClusterSize = info->recoilsInCluster;
                    }
            
                    G4int type = -1;
                    G4int subtype = -1;
                    if (proc) {
                        type = proc->GetProcessType();
                        subtype = proc->GetProcessSubType();
                    }
                    
                    fOutputManager.PushRecoilVolumeNumber(vol->volumeNumber);

                    fOutputManager.PushRecoilEventID(eventID);
                    fOutputManager.PushRecoilEventPDG(pdgCode);
                    fOutputManager.PushRecoilEventParentPDG(parentPdg);
                    fOutputManager.PushRecoilEventEnergy(energy);
                    fOutputManager.PushRecoilEventTime(NRTime);
                    fOutputManager.PushRecoilEventProcessType(type);
                    fOutputManager.PushRecoilEventProcessSubType(subtype);
                    fOutputManager.PushRecoilEventX(position.x());
                    fOutputManager.PushRecoilEventY(position.y());
                    fOutputManager.PushRecoilEventZ(position.z());
                    fOutputManager.PushRecoilEventU(momentumDirection.x());
                    fOutputManager.PushRecoilEventV(momentumDirection.y());
                    fOutputManager.PushRecoilEventW(momentumDirection.z());
                    fOutputManager.IncrementNRecoils();
                    fOutputManager.PushRecoilClusterSize(recoilClusterSize);

                    // Mark this recoil as handed to external transporter
                    auto* info = new PaleoSimTrackInformation();
                    info->externallyTransported = true;
                    const_cast<G4Track*>(sec)->SetUserInformation(info);
                }
            }
        }
    }
    prevVolume = preStepPoint->GetPhysicalVolume();
}
