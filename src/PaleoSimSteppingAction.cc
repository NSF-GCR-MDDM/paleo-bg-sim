#include "PaleoSimSteppingAction.hh"
#include "G4Event.hh"
#include "G4Step.hh"
#include "G4Track.hh"
#include "G4TrackStatus.hh"
#include "G4ParticleDefinition.hh"
#include "G4UnitsTable.hh"
#include "G4EventManager.hh"
#include "G4VProcess.hh"
#include "PaleoSimUserEventInformation.hh"
#include "PaleoSimEventAction.hh"
#include "PaleoSimTrackInformation.hh"
#include "G4HadronicProcessType.hh"
#include "G4HadronicProcess.hh"
#include "G4Nucleus.hh"
#include "G4EmProcessSubType.hh"
#include "G4Material.hh"
#include "G4PhysicalConstants.hh"
#include <cmath>
#include <map>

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

    /////////////////////////////////
    // RECOIL AND DAMAGE RECORDING //
    /////////////////////////////////
    if (fMessenger.GetRecoilTreeStatus()) {

        //Only steps that start in a recoil volume
        G4String preStepVolumeName = preStepVolume->GetName();
        const auto& recoilVolumes = fMessenger.GetRecoilTreeVolumes();
        if (std::find(recoilVolumes.begin(), recoilVolumes.end(), preStepVolumeName) != recoilVolumes.end()) {

            fOutputManager.PushRecoilEventID(eventID);
            PaleoSimVolumeDefinition* vol = fMessenger.GetVolumeByName(preStepVolumeName);

            //Host atoms (Z, A), filled once from the recoil volume's material
            if (fHostIsotopes.empty()) {
                for (const auto* element : *preStepPoint->GetMaterial()->GetElementVector()) {
                    for (const auto* isotope : *element->GetIsotopeVector()) {
                        fHostIsotopes.insert({isotope->GetZ(), isotope->GetN()});
                    }
                }
            }

            auto* trackInfo = dynamic_cast<PaleoSimTrackInformation*>(track->GetUserInformation());
            if (!trackInfo) {
                trackInfo = new PaleoSimTrackInformation();
                const_cast<G4Track*>(track)->SetUserInformation(trackInfo);
            }
            //Stage particles entering or originating in the recoil volume
            if (trackInfo->particleIndex < 0) {
                PaleoSimOutputManager::ParticleRecord entry;
                entry.pdg = particleDef->GetPDGEncoding();
                entry.volumeNumber = vol->volumeNumber;
                entry.initialEnergy = preStepPoint->GetKineticEnergy();
                entry.initialPosition = preStepPoint->GetPosition();
                entry.initialDirection = preStepPoint->GetMomentumDirection();
                entry.initialTime = preStepPoint->GetGlobalTime();

                trackInfo->particleIndex = fOutputManager.PushParticle(entry);
            }

            //Primaries and particles entering the volume get a bookkeeping entry
            G4bool isPrimary = (track->GetParentID() == 0);
            G4bool isEntering = (preStepPoint->GetStepStatus() == fGeomBoundary);
            if (trackInfo->recoilIndex < 0 && (isPrimary || isEntering)) {
                const G4VProcess* creatorProc = track->GetCreatorProcess();
                G4int creatorType = creatorProc ? creatorProc->GetProcessType() : -1;
                G4int creatorSubType = creatorProc ? creatorProc->GetProcessSubType() : -1;
                trackInfo->recoilIndex = fOutputManager.PushRecoil(particleDef->GetPDGEncoding(), 0,
                                                    preStepPoint->GetKineticEnergy(),
                                                    preStepPoint->GetPosition(),
                                                    preStepPoint->GetMomentumDirection(),
                                                    preStepPoint->GetGlobalTime(),
                                                    creatorType, creatorSubType, vol->volumeNumber,
                                                    0, -1); //getTrack, parentRecoilIndex
            }

            //Interaction indices for processes contributing secondaries during this step
            std::map<const G4VProcess*, int> interactionIndices;
            //Step through secondaries
            auto secondaries = step->GetSecondaryInCurrentStep();
            if (secondaries) {
                G4int parentPdg = particleDef->GetPDGEncoding();
                G4bool parentIsHost = trackInfo->isHost;

                for (const auto& sec : *secondaries) {
                    G4int pdgCode = sec->GetParticleDefinition()->GetPDGEncoding();

                    const G4VProcess* proc = sec->GetCreatorProcess();
                    G4int type = proc ? proc->GetProcessType() : -1;
                    G4int subtype = proc ? proc->GetProcessSubType() : -1;
                    //Stage the creation interaction if not already recorded
                    if (interactionIndices.count(proc) == 0) {
                        PaleoSimOutputManager::InteractionRecord interaction;
                        interaction.projectileIndex = trackInfo->particleIndex;
                        interaction.volumeNumber = vol->volumeNumber;

                        interaction.processType = type;
                        interaction.processSubType = subtype;

                        interaction.position = sec->GetPosition();
                        interaction.time = sec->GetGlobalTime();

                        interaction.preStepEnergy = preStepPoint->GetKineticEnergy();
                        interaction.incomingEnergy = interaction.preStepEnergy;
                        interaction.incomingDirection = preStepPoint->GetMomentumDirection();

                        interactionIndices[proc] = fOutputManager.PushInteraction(interaction);
                    }

                    G4int interactionIndex = interactionIndices.at(proc);
                    G4int Z = std::lround(sec->GetParticleDefinition()->GetPDGCharge()/eplus);
                    G4int A = sec->GetParticleDefinition()->GetBaryonNumber();

                    auto* secInfo = new PaleoSimTrackInformation();
                    //Stage every secondary to preserve complete ancestry
                    PaleoSimOutputManager::ParticleRecord entry;
                    entry.pdg = pdgCode;
                    entry.parentIndex = trackInfo->particleIndex;
                    entry.creationInteractionIndex = interactionIndex;
                    entry.volumeNumber = vol->volumeNumber;
                    entry.initialEnergy = sec->GetKineticEnergy();
                    entry.initialPosition = sec->GetPosition();
                    entry.initialDirection = sec->GetMomentumDirection();
                    entry.initialTime = sec->GetGlobalTime();
                    secInfo->particleIndex = fOutputManager.PushParticle(entry);
                    fOutputManager.GetInteraction(interactionIndex).secondaryIndices.push_back(secInfo->particleIndex);
                    //For Coulomb scattering, the secondary nucleus is the target
                    if (type == fElectromagnetic && subtype == fCoulombScattering) {
                        auto& interaction = fOutputManager.GetInteraction(interactionIndex);

                        if (interaction.secondaryIndices.size() == 1 && Z > 0 && A >= Z) {
                            interaction.targetZ = Z;
                            interaction.targetA = A;
                        }
                        else {
                            interaction.targetZ = -1;
                            interaction.targetA = -1;
                        }
                    }
                    
                    secInfo->isHost = fHostIsotopes.count({Z, A}) > 0;
                    const_cast<G4Track*>(sec)->SetUserInformation(secInfo);
                    G4bool secondaryIsElastic = (type == fElectromagnetic && subtype == fCoulombScattering) || (type == fHadronic && subtype == fHadronElastic);

                    if (trackInfo->isHost && secInfo->isHost && secondaryIsElastic) {
                        continue; //TODO: this double counts
                    }

                    if (secInfo->isHost) {
                        secInfo->recoilIndex = fOutputManager.PushRecoil(pdgCode, parentPdg, sec->GetKineticEnergy(),
                                                    sec->GetPosition(), sec->GetMomentumDirection(),
                                                    sec->GetGlobalTime(), type, subtype,
                                                    vol->volumeNumber, 1, trackInfo->recoilIndex); //getTrack, parentRecoilIndex
                        continue;
                    }

                    secInfo->recoilIndex = fOutputManager.PushRecoil(pdgCode, parentPdg, sec->GetKineticEnergy(),
                                                    sec->GetPosition(), sec->GetMomentumDirection(),
                                                    sec->GetGlobalTime(), type, subtype,
                                                    vol->volumeNumber, 0, trackInfo->recoilIndex); //getTrack, parentRecoilIndex
                }
            }

            //Identify the process defining the end of the step
            const G4VProcess* stepProc = postStepPoint->GetProcessDefinedStep();

            if (stepProc) {
                G4int stepType = stepProc->GetProcessType();
                G4int stepSubType = stepProc->GetProcessSubType();

                //Record nuclear reactions and decays even without secondaries
                G4bool recordInteraction = (stepType == fHadronic && stepSubType != fHadronElastic) || (stepType == fDecay);

                //Stage the interaction if it was not recorded in the secondary loop
                if (recordInteraction && interactionIndices.count(stepProc) == 0) {
                    PaleoSimOutputManager::InteractionRecord interaction;
                    interaction.projectileIndex = trackInfo->particleIndex;
                    interaction.volumeNumber = vol->volumeNumber;

                    interaction.processType = stepType;
                    interaction.processSubType = stepSubType;

                    interaction.position = postStepPoint->GetPosition();
                    interaction.time = postStepPoint->GetGlobalTime();

                    interaction.preStepEnergy = preStepPoint->GetKineticEnergy();
                    interaction.incomingEnergy = interaction.preStepEnergy;
                    interaction.incomingDirection = preStepPoint->GetMomentumDirection();

                    interactionIndices[stepProc] = fOutputManager.PushInteraction(interaction);
                }

                //Update the outgoing projectile state for the recorded interaction
                if (interactionIndices.count(stepProc) > 0) {
                    auto& interaction = fOutputManager.GetInteraction(interactionIndices.at(stepProc));

                    interaction.position = postStepPoint->GetPosition();
                    interaction.time = postStepPoint->GetGlobalTime();

                    //Identify the target nucleus for hadronic interactions
                    if (stepType == fHadronic) {
                        const auto* hadronicProc = dynamic_cast<const G4HadronicProcess*>(stepProc);

                        if (hadronicProc) {
                            const G4Nucleus* target = hadronicProc->GetTargetNucleus();

                            if (target && target->GetZ_asInt() > 0 &&
                                target->GetA_asInt() >= target->GetZ_asInt()) {
                                interaction.targetZ = target->GetZ_asInt();
                                interaction.targetA = target->GetA_asInt();
                            }
                        }
                    }

                    G4TrackStatus status = track->GetTrackStatus();

                    if (status != fStopAndKill && status != fKillTrackAndSecondaries) {
                        interaction.survivingProjectileIndex = trackInfo->particleIndex;
                        interaction.outgoingProjectileEnergy = postStepPoint->GetKineticEnergy();
                        interaction.outgoingProjectileDirection = postStepPoint->GetMomentumDirection();
                    }
                }
            }

            //Identify surviving nuclei in each recorded interaction
            for (const auto& item : interactionIndices) {
                auto& interaction = fOutputManager.GetInteraction(item.second);

                G4bool isCoulomb =
                    interaction.processType == fElectromagnetic &&
                    interaction.processSubType == fCoulombScattering;

                G4bool isHadronic = interaction.processType == fHadronic;
                G4bool isDecay = interaction.processType == fDecay;

                G4bool isElastic = isCoulomb ||
                    (isHadronic && interaction.processSubType == fHadronElastic);

                if (!isHadronic && !isCoulomb && !isDecay) continue;

                auto projectileZA = GetNuclearZA(
                    fOutputManager.GetParticle(interaction.projectileIndex).pdg);

                std::pair<G4int, G4int> targetZA = {
                    interaction.targetZ, interaction.targetA
                };

                G4bool hasTarget = interaction.targetZ > 0 &&
                                   interaction.targetA >= interaction.targetZ;

                //One potential vacancy per participating lattice target
                interaction.potentialVacancy = hasTarget;

                G4bool projectileContinues =
                    interaction.survivingProjectileIndex == interaction.projectileIndex;

                std::vector<int> projectileMatches;
                std::vector<int> targetMatches;

                //Identify candidate surviving nuclei
                for (int index : interaction.secondaryIndices) {
                    auto secondaryZA = GetNuclearZA(
                        fOutputManager.GetParticle(index).pdg);

                    if (!projectileContinues && projectileZA.second > 0 &&
                        secondaryZA == projectileZA) {
                        projectileMatches.push_back(index);
                    }

                    if (hasTarget && secondaryZA == targetZA) {
                        targetMatches.push_back(index);
                    }
                }

                //Ordinary elastic scattering with one explicit target recoil
                if (isElastic && interaction.secondaryIndices.size() == 1 &&
                    targetMatches.size() == 1) {
                    interaction.survivingTargetIndex = targetMatches.front();
                }
                else {
                    //Projectile and target identities cannot be distinguished
                    //if they have identical Z,A and neither is independently identified
                    G4bool ambiguousIdentity = hasTarget &&
                        !projectileContinues && projectileZA == targetZA;

                    if (!ambiguousIdentity) {
                        if (targetMatches.size() == 1) {
                            interaction.survivingTargetIndex = targetMatches.front();
                        }

                        if (!isCoulomb && (isDecay || hasTarget) &&
                            projectileMatches.size() == 1) {
                            interaction.survivingProjectileIndex =
                                projectileMatches.front();
                        }
                    }
                }

                //Reconstruct incoming energy for two-body elastic scattering
                if (isElastic && projectileContinues &&
                    interaction.survivingTargetIndex >= 0 &&
                    interaction.secondaryIndices.size() == 1 &&
                    interaction.outgoingProjectileEnergy >= 0.) {

                    interaction.incomingEnergy =
                        interaction.outgoingProjectileEnergy +
                        fOutputManager.GetParticle(
                            interaction.survivingTargetIndex).initialEnergy;
                }

                //A surviving target is a displaced lattice nucleus
                if (interaction.survivingTargetIndex >= 0) {
                    fOutputManager.GetParticle(
                        interaction.survivingTargetIndex).isLatticeRecoil = true;
                }

                //A surviving projectile inherits its previous classification
                if (interaction.survivingProjectileIndex >= 0) {
                    fOutputManager.GetParticle(
                        interaction.survivingProjectileIndex).isLatticeRecoil =
                        trackInfo->isLatticeRecoil;
                }
            }
            
            //Propagate lattice recoil classification to secondary tracks
            if (secondaries) {
                for (const auto& sec : *secondaries) {
                    auto* secInfo = dynamic_cast<PaleoSimTrackInformation*>(
                        sec->GetUserInformation());

                    if (secInfo && secInfo->particleIndex >= 0) {
                        secInfo->isLatticeRecoil =
                            fOutputManager.GetParticle(
                                secInfo->particleIndex).isLatticeRecoil;
                    }
                }
            }
        }
    }
    prevVolume = preStepPoint->GetPhysicalVolume();
}


//Return (Z, A), ignoring nuclear excitation state
std::pair<G4int, G4int> PaleoSimSteppingAction::GetNuclearZA(G4int pdg) {
    if (pdg == 2212) return {1, 1}; //Proton
    if (pdg == 2112) return {0, 1}; //Neutron

    if (pdg >= 1000000000 && pdg < 1010000000) {
        return {(pdg / 10000) % 1000, (pdg / 10) % 1000};
    }

    return {-1, -1}; //Not an ordinary nucleus
}