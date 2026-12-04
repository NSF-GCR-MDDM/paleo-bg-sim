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
#include "G4HadronicProcessType.hh"
#include "G4EmProcessSubType.hh"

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
            // Safety check for particles leaving the world volume
            if (preStepVolume && postStepVolume) {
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
    }

    //////////////////////////
    // SECONDARY CAPTURE TREE //
    //////////////////////////
    if (fMessenger.GetSecondaryCaptureTreeStatus()) {
        const G4int& particlePDG = particleDef->GetPDGEncoding();

        // Safety check for particles leaving the world volume
        if (postStepVolume) {

            // Check if particle is heavier than an electron
            if (particleDef->GetPDGMass() > 0.511*MeV) {

                //Check if it enters the volume (pre-step point is on the boundary)
                if (preStepPoint->GetStepStatus() == fGeomBoundary) {
                    // Get the capture volumes
                    const auto& captureVolumes = fMessenger.GetSecondaryCaptureTreeVolumes();

                    // Get volume names and check if we need to capture this particle
                    const G4String& prevVolName = preStepVolume->GetName();
                    const G4String& curVolName = postStepVolume->GetName();

                    // TODO: Currently using two volumes to define boundary, need to modify to accommodate capturing at the top surface of any volume
                    if ((std::find(captureVolumes.begin(), captureVolumes.end(), prevVolName) != captureVolumes.end()) &&
                        (std::find(captureVolumes.begin(), captureVolumes.end(), curVolName) != captureVolumes.end())) {
                            // Push eventID
                            fOutputManager.PushSecondaryCaptureEventID(eventID);
                            fOutputManager.PushSecondaryCaptureEventEntryPDG(particlePDG);

                            G4double energy = preStepPoint->GetKineticEnergy();
                            fOutputManager.PushSecondaryCaptureEventEntryEnergy(energy);

                            G4ThreeVector position = preStepPoint->GetPosition();
                            fOutputManager.PushSecondaryCaptureEventEntryX(position.x());
                            fOutputManager.PushSecondaryCaptureEventEntryY(position.y());
                            fOutputManager.PushSecondaryCaptureEventEntryZ(position.z());

                            G4ThreeVector momentumDirection = preStepPoint->GetMomentumDirection();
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
    }

    /////////////////
    // RECOIL TREE //
    /////////////////
    //Records the recoils we plug external track sampler (TRIM) tracks into, plus bookkeeping entries for where they came from.
    //Definitions:
    //  Light:     |PDG| < 1000030000 (Z <= 2, plus non-nuclear particles: n, gammas, electrons, muons, pions...)
    //  Heavy:     everything else (Z >= 3)
    //  Elastic:   EM Coulomb scattering (processType 2, processSubType 1) or hadronic elastic (processType 4, processSubType 111)
    //  Inelastic: anything that isn't elastic, including reactions, captures, and decays
    //Rules, applied in recoil volumes:
    //  1. Bookkeeping entries (getTrack=0): light particles, primaries, and particles entering a recoil volume.
    //     Geant4 transports them. At the end of the event, ones with no written children are dropped.
    //  2. A heavy knocked out elastically by a bookkeeping track is recorded (getTrack=1, groupByParent=1).
    //  3. A heavy created inelastically is recorded (getTrack=1, groupByParent=0), whatever its parent.
    //  4. Anything knocked out elastically by a getTrack track is part of that track's external cascade
    //     (inTrackCascade). Neither it nor any of its secondaries is recorded.
    //  5. Every entry records its end state: where it stops, undergoes an inelastic process, or leaves the recoil
    //     volume (endEnergy, end position, leftCrystal). The external track is cut off at endEnergy.
    //NOTE: energy is the kinetic energy at creation, NOT the energy deposited. The external track sampler handles
    //ranging out.
    if (fMessenger.GetRecoilTreeStatus()) {

        //Check whether the pre-step volume is in one of the recoil volumes we're tracking
        G4String preStepVolumeName = preStepVolume->GetName();
        const auto& recoilVolumes = fMessenger.GetRecoilTreeVolumes();
        if (std::find(recoilVolumes.begin(), recoilVolumes.end(), preStepVolumeName) != recoilVolumes.end()) {

            fOutputManager.PushRecoilEventID(eventID);
            PaleoSimVolumeDefinition* vol = fMessenger.GetVolumeByName(preStepVolumeName);

            //Get this track's info, creating it if the track doesn't have any yet
            auto* trackInfo = dynamic_cast<PaleoSimTrackInformation*>(track->GetUserInformation());
            if (!trackInfo) {
                trackInfo = new PaleoSimTrackInformation();
                const_cast<G4Track*>(track)->SetUserInformation(trackInfo);
            }

            ///////////////////////////////////////////////////////////////////////
            //Rule 1: bookkeeping entry for primaries and particles entering here//
            ///////////////////////////////////////////////////////////////////////
            G4bool isPrimary = false;
            if (track->GetParentID() == 0) {
                isPrimary = true;
            }
            G4bool isEntering = false; 
            if (preStepPoint->GetStepStatus() == fGeomBoundary) {
                isEntering = true;
            }
            //Unset index, not part of the cascade, and either a primary particle or a particle entering the volume
            if (trackInfo->recoilIndex < 0 && !trackInfo->inTrackCascade && (isPrimary || isEntering)) {
                const G4VProcess* creatorProc = track->GetCreatorProcess();
                G4int creatorType = -1;
                G4int creatorSubType = -1;
                if (creatorProc) {
                    creatorType = creatorProc->GetProcessType();
                    creatorSubType = creatorProc->GetProcessSubType();
                }
                //Parent PDG is unknown here (0): the parent is either nothing (primary) or outside the recoil volume
                trackInfo->recoilIndex = fOutputManager.PushRecoil(particleDef->GetPDGEncoding(), 0,
                                                                   preStepPoint->GetKineticEnergy(),
                                                                   preStepPoint->GetPosition(),
                                                                   preStepPoint->GetMomentumDirection(),
                                                                   preStepPoint->GetGlobalTime(),
                                                                   creatorType, creatorSubType, vol->volumeNumber,
                                                                   0, 0, -1); //getTrack, groupByParent, parentRecoilIndex
            }

            /////////////////////////////////////////////
            //Rules 1-4: sort this step's secondaries//
            /////////////////////////////////////////////
            auto secondaries = step->GetSecondaryInCurrentStep();
            if (secondaries) {
                G4int parentPdg = particleDef->GetPDGEncoding();

                for (const auto& sec : *secondaries) {
                    G4int pdgCode = sec->GetParticleDefinition()->GetPDGEncoding();

                    const G4VProcess* proc = sec->GetCreatorProcess();
                    G4int type = -1;
                    G4int subtype = -1;
                    if (proc) {
                        type = proc->GetProcessType();
                        subtype = proc->GetProcessSubType();
                    }

                    //Check if this is a light secondary
                    G4bool isLight = (std::abs(pdgCode) < 1000030000);
                    //Check if it was created in an elastic scattering process
                    G4bool isElastic = (type == fElectromagnetic && subtype == fCoulombScattering) || (type == fHadronic && subtype == fHadronElastic);

                    //Every secondary gets track info, so its own steps know how to treat it
                    auto* secInfo = new PaleoSimTrackInformation();
                    const_cast<G4Track*>(sec)->SetUserInformation(secInfo);

                    //Rule 4: anything produced by a cascade member is part of the same cascade
                    //This is an approximation, a potential TODO is more complicated logic but it should be fine
                    if (trackInfo->inTrackCascade) {
                        secInfo->inTrackCascade = true;
                        continue;
                    }

                    //Rule 4: anything a getTrack track knocks out elastically is part of its cascade
                    if (trackInfo->getTrack && isElastic) {
                        secInfo->inTrackCascade = true;
                        continue;
                    }

                    //Rule 1: light secondaries get a bookkeeping entry. Geant4 transports them
                    if (isLight) {
                        secInfo->recoilIndex = fOutputManager.PushRecoil(pdgCode, parentPdg, sec->GetKineticEnergy(),
                                                                         sec->GetPosition(), sec->GetMomentumDirection(),
                                                                         sec->GetGlobalTime(), type, subtype,
                                                                         vol->volumeNumber, 0, 0, trackInfo->recoilIndex); //getTrack, groupByParent, parentRecoilIndex)
                        secInfo->getTrack = false;
                        continue;
                    }

                    //Rule 2: heavy knocked out elastically by a bookkeeping track
                    if (isElastic) {
                        secInfo->recoilIndex = fOutputManager.PushRecoil(pdgCode, parentPdg, sec->GetKineticEnergy(),
                                                                         sec->GetPosition(), sec->GetMomentumDirection(),
                                                                         sec->GetGlobalTime(), type, subtype,
                                                                         vol->volumeNumber, 1, 1, trackInfo->recoilIndex); //getTrack, groupByParent, parentRecoilIndex)
                        secInfo->getTrack = true;
                        continue;
                    }

                    //Rule 3: heavy created inelastically, whatever its parent
                    secInfo->recoilIndex = fOutputManager.PushRecoil(pdgCode, parentPdg, sec->GetKineticEnergy(),
                                                                     sec->GetPosition(), sec->GetMomentumDirection(),
                                                                     sec->GetGlobalTime(), type, subtype,
                                                                     vol->volumeNumber, 1, 0, trackInfo->recoilIndex); //getTrack, groupByParent, parentRecoilIndex)
                    secInfo->getTrack = true;
                }
            }

            //////////////////////////////////////////////////////////////////////////////////
            //Rule 5: end state - where it stops, undergoes an inelastic process, or leaves//
            //////////////////////////////////////////////////////////////////////////////////
            //Skip tracks that already left: their end state stays at their first exit
            if (trackInfo->recoilIndex >= 0 && !trackInfo->leftCrystal) {
                //Leaving the recoil volume, including leaving the world (post-step volume is null)
                G4bool leftVolume = !postStepVolume ||
                    std::find(recoilVolumes.begin(), recoilVolumes.end(), postStepVolume->GetName()) == recoilVolumes.end();

                if (leftVolume) {
                    fOutputManager.SetRecoilEnd(trackInfo->recoilIndex, postStepPoint->GetKineticEnergy(),
                                                postStepPoint->GetPosition(), 1);
                    trackInfo->leftCrystal = true;
                }
                else if (track->GetTrackStatus() != fAlive) {
                    //The track stopped, or was killed by the process that ended this step. If that process was inelastic
                    //(hadronic but not elastic, or a decay), its energy then is the pre-step energy, since the post-step
                    //energy is already 0. If it just stopped, its end energy is 0
                    G4double endEnergy = 0.;
                    const G4VProcess* endProc = postStepPoint->GetProcessDefinedStep();
                    if (endProc) {
                        G4bool hadronicInelastic = (endProc->GetProcessType() == fHadronic &&
                                                    endProc->GetProcessSubType() != fHadronElastic);
                        G4bool decay = (endProc->GetProcessType() == fDecay);
                        if (hadronicInelastic || decay) {
                            endEnergy = preStepPoint->GetKineticEnergy();
                        }
                    }
                    fOutputManager.SetRecoilEnd(trackInfo->recoilIndex, endEnergy, postStepPoint->GetPosition(), 0);
                }
            }
        }
    }
    prevVolume = preStepPoint->GetPhysicalVolume();
}
