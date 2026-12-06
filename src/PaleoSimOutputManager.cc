#include "PaleoSimOutputManager.hh"

#include "G4RootAnalysisManager.hh"
#include "G4Exception.hh"
#include "G4Threading.hh"
#include "G4ThreeVector.hh"
#include "G4ProcessType.hh"
#include "G4HadronicProcessType.hh"
#include "G4EmProcessSubType.hh"
#include "G4SystemOfUnits.hh"
#include "G4ios.hh"

#include <filesystem>
#include <string>

#include "G4VisExecutive.hh"
#include "G4VisManager.hh"
#include "G4UImanager.hh"


// Constructor
PaleoSimOutputManager::PaleoSimOutputManager(PaleoSimMessenger& messenger)
    : fMessenger(messenger) {}


// Book ntuples - i.e. create trees
void PaleoSimOutputManager::Book() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  // Merge worker ntuples into one ROOT file when running multithreaded
  fMergeNtuples = G4Threading::IsMultithreadedApplication();
  if (fMergeNtuples) {
    analysisManager->SetNtupleMerging(true);
  }

  //Create Trees
  BookHeader();
  BookGeometry();
  if (fMessenger.GetPrimariesTreeStatus()) {
    BookPrimaries();
  }
  if (fMessenger.GetMINTreeStatus()) {
    BookMIN();
  }
  if (fMessenger.GetNeutronTallyTreeStatus()) {
    BookNeutronTally();
  }
  if (fMessenger.GetSecondaryCaptureTreeStatus()) {
    BookSecondaryCapture();
  }
  if (fMessenger.GetRecoilTreeStatus()) {
    BookRecoil();
  }
  if (fMessenger.GetDamageTreeStatus()) {
    BookDamage();
  }
}


// Open output file and write run-level information
void PaleoSimOutputManager::BeginOfRun() {
  //Get output file, check the path to it exists
  std::filesystem::path outputPath(std::string(fMessenger.GetOutputPath())); 
  std::filesystem::path outputDir = outputPath.parent_path();
  if (!G4Threading::IsWorkerThread()) {
    if (!outputDir.empty() && !std::filesystem::is_directory(outputDir)) {
      G4Exception("PaleoSimOutputManager","outputFolderMissing",FatalException,("Specified output folder does not exist: "+outputDir.string()).c_str());
    }
  }

  //Open output file
  auto* analysisManager = G4RootAnalysisManager::Instance();

  if (!analysisManager->OpenFile(outputPath.string())) {
    G4Exception("PaleoSimOutputManager","outputFileOpenFailed",FatalException,("Failed to create output file: "+outputPath.string()).c_str());
  }

  //Sequential runs write run-level ntuples here.
  //For MT, worker 0 writes the single copy that will be merged into the output file.
  if (!fMergeNtuples || ((G4Threading::IsWorkerThread() && G4Threading::G4GetThreadId() == 0))) {
    FillRunLevelNtuples();

    //manual testing here
    
  }
}


// Write and close
void PaleoSimOutputManager::EndOfRun() {
  auto* analysisManager = G4RootAnalysisManager::Instance();
  analysisManager->Write();
  analysisManager->CloseFile();
}


// Book header ntuple
void PaleoSimOutputManager::BookHeader() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fHeaderID = analysisManager->CreateNtuple("headerTree","Run meta information");

  fHeaderNpsCol = analysisManager->CreateNtupleDColumn(fHeaderID, "nps");
  fHeaderSourceTypeCol = analysisManager->CreateNtupleSColumn(fHeaderID, "sourceType");

  //Add your own generator commands here
  //CUSTOM_GENERATOR_HOOK
  //
  //Mei & Hime muon generator
  if (fMessenger.GetSourceType()=="meiHimeMuonGenerator") {
    fHeaderMeiHimeEffectiveDepthCol = analysisManager->CreateNtupleDColumn(fHeaderID, "meiHimeMuonEffectiveDepth_mm");
    fHeaderMeiHimeFluxNormalizationCol = analysisManager->CreateNtupleDColumn(fHeaderID, "meiHimeFluxNormalization_per_cm2_per_s");
  }

  //CRY generator
  if (fMessenger.GetSourceType()=="CRYGenerator") {
    fHeaderCRYAltitudeCol = analysisManager->CreateNtupleDColumn(fHeaderID, "CRYAltitude_m");
    fHeaderCRYLatitudeCol = analysisManager->CreateNtupleDColumn(fHeaderID, "CRYLatitude");
    fHeaderCRYNormCol = analysisManager->CreateNtupleDColumn(fHeaderID, "showers_per_cm2_per_s");
  }

  //Secondary capture generator
  if (fMessenger.GetSourceType()=="SCTGenerator") {
    fHeaderSCTCapturedParticlesCol = analysisManager->CreateNtupleIColumn(fHeaderID, "SCTCapturedParticles");
  }

  //MUTE generator
  if (fMessenger.GetSourceType()=="muteGenerator") {
    fHeaderMuteFluxNormalizationCol = analysisManager->CreateNtupleDColumn(fHeaderID, "muteFluxNormalization");
  }

  analysisManager->FinishNtuple(fHeaderID);
}


// Book geometry ntuple
void PaleoSimOutputManager::BookGeometry() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fGeometryID = analysisManager->CreateNtuple("fGeometryTree","Run geometry");

  fGeometryNameCol = analysisManager->CreateNtupleSColumn(fGeometryID, "name");
  fGeometryShapeCol = analysisManager->CreateNtupleSColumn(fGeometryID, "shape");
  fGeometryParentCol = analysisManager->CreateNtupleSColumn(fGeometryID, "parent");
  fGeometryMaterialCol = analysisManager->CreateNtupleSColumn(fGeometryID, "material");
  fGeometryNumberCol = analysisManager->CreateNtupleIColumn(fGeometryID, "number");
  fGeometryAbsXCol = analysisManager->CreateNtupleDColumn(fGeometryID, "abs_x");
  fGeometryAbsYCol = analysisManager->CreateNtupleDColumn(fGeometryID, "abs_y");
  fGeometryAbsZCol = analysisManager->CreateNtupleDColumn(fGeometryID, "abs_z");

  analysisManager->CreateNtupleDColumn(fGeometryID, "pointCloud_xs", fGeomXs);
  analysisManager->CreateNtupleDColumn(fGeometryID, "pointCloud_ys", fGeomYs);
  analysisManager->CreateNtupleDColumn(fGeometryID, "pointCloud_zs", fGeomZs);

  analysisManager->FinishNtuple(fGeometryID);
}


// Book primaries ntuple
void PaleoSimOutputManager::BookPrimaries() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fPrimariesID = analysisManager->CreateNtuple("primariesTree", "Generated primary particles");

  fPrimaryEventIDCol = analysisManager->CreateNtupleIColumn(fPrimariesID, "eventID");
  analysisManager->CreateNtupleIColumn(fPrimariesID, "pdgID", fPrimaryPdgID);
  analysisManager->CreateNtupleDColumn(fPrimariesID, "energy", fPrimaryEnergy);
  analysisManager->CreateNtupleDColumn(fPrimariesID, "x", fPrimaryX);
  analysisManager->CreateNtupleDColumn(fPrimariesID, "y", fPrimaryY);
  analysisManager->CreateNtupleDColumn(fPrimariesID, "z", fPrimaryZ);
  analysisManager->CreateNtupleDColumn(fPrimariesID, "px", fPrimaryPx);
  analysisManager->CreateNtupleDColumn(fPrimariesID, "py", fPrimaryPy);
  analysisManager->CreateNtupleDColumn(fPrimariesID, "pz", fPrimaryPz);

  //CUSTOM_GENERATOR_HOOK
  //Add branches stored to primary tree here - these take default values if not set but we
  //keep them in code to avoid potential errors later.
  //
  // Mei & Hime muon generator - first two also used for mute generator
  fPrimaryMuonThetaCol = analysisManager->CreateNtupleDColumn(fPrimariesID, "muonTheta");
  fPrimaryMuonPhiCol = analysisManager->CreateNtupleDColumn(fPrimariesID, "muonPhi");
  fPrimaryMuonSlantCol = analysisManager->CreateNtupleDColumn(fPrimariesID, "muonSlant");
  //

  analysisManager->FinishNtuple(fPrimariesID);
}


// Book muon-induced neutron ntuple
void PaleoSimOutputManager::BookMIN() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fMINID = analysisManager->CreateNtuple("MINTree", "Muon-induced neutrons");

  fMINEventIDCol = analysisManager->CreateNtupleIColumn(fMINID, "eventID");
  fMINMultiplicityCol = analysisManager->CreateNtupleIColumn(fMINID, "multiplicity");
  analysisManager->CreateNtupleDColumn(fMINID, "angleRelToMuon", fMINEventAngleRelMuon);
  analysisManager->CreateNtupleDColumn(fMINID, "energy", fMINEventEnergy);
  analysisManager->CreateNtupleDColumn(fMINID, "distanceToMuonTrack", fMINEventDistanceToMuonTrack);

  analysisManager->FinishNtuple(fMINID);
}


// Book neutron tally ntuple
void PaleoSimOutputManager::BookNeutronTally() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fNeutronTallyID = analysisManager->CreateNtuple("neutronTallyTree", "Muon-induced neutrons entering cavity");

  fNeutronTallyEventIDCol = analysisManager->CreateNtupleIColumn(fNeutronTallyID, "eventID");
  fNeutronTallyMultiplicityCol = analysisManager->CreateNtupleIColumn(fNeutronTallyID, "numNeutronsEntered");
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "entry_energy", fNeutron_entryEnergy);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "entry_x", fNeutron_entryX);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "entry_y", fNeutron_entryY);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "entry_z", fNeutron_entryZ);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "entry_u", fNeutron_entryU);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "entry_v", fNeutron_entryV);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "entry_w", fNeutron_entryW);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "angleRelMuon", fNeutron_angle);
  analysisManager->CreateNtupleDColumn(fNeutronTallyID, "distanceToMuonTrack", fNeutron_distance);
  analysisManager->CreateNtupleIColumn(fNeutronTallyID, "volumeNumbers", fNeutronTallyVolumeNumbers);
  analysisManager->CreateNtupleIColumn(fNeutronTallyID, "prevVolumeNumbers", fPrevNeutronTallyVolumeNumbers);

  analysisManager->FinishNtuple(fNeutronTallyID);
}


// Book secondary capture ntuple
void PaleoSimOutputManager::BookSecondaryCapture() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fSecondaryCaptureID = analysisManager->CreateNtuple("secondaryCaptureTree", "Muon-induced secondaries passing through boundary between volumes");

  fSecondaryCaptureEventIDCol = analysisManager->CreateNtupleIColumn(fSecondaryCaptureID, "eventID");
  analysisManager->CreateNtupleIColumn(fSecondaryCaptureID, "pdgCode", fSecondary_entryPDG);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "energy", fSecondary_entryEnergy);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "entry_x", fSecondary_entryX);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "entry_y", fSecondary_entryY);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "entry_z", fSecondary_entryZ);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "entry_u", fSecondary_entryU);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "entry_v", fSecondary_entryV);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "entry_w", fSecondary_entryW);
  analysisManager->CreateNtupleDColumn(fSecondaryCaptureID, "creation_z", fSecondary_creationZ);

  analysisManager->FinishNtuple(fSecondaryCaptureID);
}


// Book recoil ntuple
void PaleoSimOutputManager::BookRecoil() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fRecoilID = analysisManager->CreateNtuple("recoilTree", "Ion recoils in target");

  fRecoilEventIDCol = analysisManager->CreateNtupleIColumn(fRecoilID, "historyNum");
  analysisManager->CreateNtupleIColumn(fRecoilID, "parent_pdgCode", fRecoilEventParentPDGCode);
  analysisManager->CreateNtupleIColumn(fRecoilID, "parent_recoilIndex", fRecoilEventParentRecoilIndex);
  analysisManager->CreateNtupleIColumn(fRecoilID, "pdgCode", fRecoilEventPDGCode);
  analysisManager->CreateNtupleIColumn(fRecoilID, "recoilIndex", fRecoilEventRecoilIndex);
  analysisManager->CreateNtupleDColumn(fRecoilID, "energy", fRecoilEventEnergy);
  analysisManager->CreateNtupleDColumn(fRecoilID, "x", fRecoilEventX);
  analysisManager->CreateNtupleDColumn(fRecoilID, "y", fRecoilEventY);
  analysisManager->CreateNtupleDColumn(fRecoilID, "z", fRecoilEventZ);
  analysisManager->CreateNtupleDColumn(fRecoilID, "u", fRecoilEventU);
  analysisManager->CreateNtupleDColumn(fRecoilID, "v", fRecoilEventV);
  analysisManager->CreateNtupleDColumn(fRecoilID, "w", fRecoilEventW);
  analysisManager->CreateNtupleDColumn(fRecoilID, "time", fRecoilEventTime);
  analysisManager->CreateNtupleIColumn(fRecoilID, "processType", fRecoilEventProcessType);
  analysisManager->CreateNtupleIColumn(fRecoilID, "processSubType", fRecoilEventProcessSubType);
  fRecoilNRecoilsCol = analysisManager->CreateNtupleIColumn(fRecoilID, "nRecoils");
  analysisManager->CreateNtupleIColumn(fRecoilID, "volumeNumbers", fRecoilVolumeNumbers);
  analysisManager->CreateNtupleIColumn(fRecoilID, "isLatticeRecoil", fRecoilEventIsLatticeRecoil);
  analysisManager->CreateNtupleIColumn(fRecoilID, "isBookkeeper", fRecoilEventIsBookkeeper);
  analysisManager->CreateNtupleIColumn(fRecoilID, "attachmentSegmentIndex", fRecoilEventAttachmentSegmentIndex);

  analysisManager->FinishNtuple(fRecoilID);
}

void PaleoSimOutputManager::BookDamage() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  fDamageID = analysisManager->CreateNtuple("damageTree", "Lattice damage segments");

  analysisManager->CreateNtupleIColumn(fDamageID, "historyNum");
  analysisManager->CreateNtupleIColumn(fDamageID, "damageIndex");
  analysisManager->CreateNtupleIColumn(fDamageID, "recoilIndex");
  analysisManager->CreateNtupleIColumn(fDamageID, "pdgCode");
  analysisManager->CreateNtupleDColumn(fDamageID, "energy");
  analysisManager->CreateNtupleDColumn(fDamageID, "endEnergy");
  analysisManager->CreateNtupleDColumn(fDamageID, "x");
  analysisManager->CreateNtupleDColumn(fDamageID, "y");
  analysisManager->CreateNtupleDColumn(fDamageID, "z");
  analysisManager->CreateNtupleDColumn(fDamageID, "u");
  analysisManager->CreateNtupleDColumn(fDamageID, "v");
  analysisManager->CreateNtupleDColumn(fDamageID, "w");
  analysisManager->CreateNtupleDColumn(fDamageID, "time");
  analysisManager->CreateNtupleIColumn(fDamageID, "volumeNumber");
  analysisManager->CreateNtupleIColumn(fDamageID, "potentialVacancy");
  analysisManager->CreateNtupleIColumn(fDamageID, "targetZ");
  analysisManager->CreateNtupleIColumn(fDamageID, "targetA");
  analysisManager->CreateNtupleIColumn(fDamageID, "attachmentSegmentIndex");
  analysisManager->CreateNtupleIColumn(fDamageID, "isInterrupted");
  analysisManager->CreateNtupleDColumn(fDamageID, "endX");
  analysisManager->CreateNtupleDColumn(fDamageID, "endY");
  analysisManager->CreateNtupleDColumn(fDamageID, "endZ");
  analysisManager->CreateNtupleIColumn(fDamageID, "processType");
  analysisManager->CreateNtupleIColumn(fDamageID, "processSubType");

  analysisManager->FinishNtuple(fDamageID);
}

// Fill run-level ntuples
void PaleoSimOutputManager::FillRunLevelNtuples() {
  auto* analysisManager = G4RootAnalysisManager::Instance();

  ////////////////////
  //Fill header tree//
  ////////////////////
  analysisManager->FillNtupleDColumn(fHeaderID, fHeaderNpsCol, static_cast<G4double>(fMessenger.GetNPS()));
  analysisManager->FillNtupleSColumn(fHeaderID, fHeaderSourceTypeCol, fMessenger.GetSourceType());

  //Add your own generator commands here
  //CUSTOM_GENERATOR_HOOK
  //
  //Mei & Hime muon generator
  if (fMessenger.GetSourceType()=="meiHimeMuonGenerator") {
    analysisManager->FillNtupleDColumn(fHeaderID, fHeaderMeiHimeEffectiveDepthCol, fMessenger.GetMeiHimeMuonEffectiveDepth());
    analysisManager->FillNtupleDColumn(fHeaderID, fHeaderMeiHimeFluxNormalizationCol, fMessenger.GetMeiHimeFluxNormalization());
  }

  //CRY generator
  if (fMessenger.GetSourceType()=="CRYGenerator") {
    analysisManager->FillNtupleDColumn(fHeaderID, fHeaderCRYAltitudeCol, fMessenger.GetCRYAltitude());
    analysisManager->FillNtupleDColumn(fHeaderID, fHeaderCRYLatitudeCol, fMessenger.GetCRYLatitude());
    analysisManager->FillNtupleDColumn(fHeaderID, fHeaderCRYNormCol, fMessenger.GetCRYNorm());
  }

  //Secondary capture generator
  if (fMessenger.GetSourceType()=="SCTGenerator") {
    analysisManager->FillNtupleIColumn(fHeaderID, fHeaderSCTCapturedParticlesCol, static_cast<G4int>(fMessenger.GetSCTCapturedParticles()));
  }

  //MUTE generator
  if (fMessenger.GetSourceType()=="muteGenerator") {
    analysisManager->FillNtupleDColumn(fHeaderID, fHeaderMuteFluxNormalizationCol, fMessenger.GetMuteFluxNormalization());
  }

  analysisManager->AddNtupleRow(fHeaderID);

  ////////////////////////
  // FILL GEOMETRY TREE //
  ////////////////////////
  for (auto* vol : fMessenger.GetVolumes()) {
    analysisManager->FillNtupleSColumn(fGeometryID, fGeometryNameCol, vol->name);
    analysisManager->FillNtupleSColumn(fGeometryID, fGeometryShapeCol, vol->shape);
    analysisManager->FillNtupleSColumn(fGeometryID, fGeometryParentCol, vol->parentName);
    analysisManager->FillNtupleSColumn(fGeometryID, fGeometryMaterialCol, vol->materialName);
    analysisManager->FillNtupleIColumn(fGeometryID, fGeometryNumberCol, vol->volumeNumber);
    analysisManager->FillNtupleDColumn(fGeometryID, fGeometryAbsXCol, vol->absolutePosition.x());
    analysisManager->FillNtupleDColumn(fGeometryID, fGeometryAbsYCol, vol->absolutePosition.y());
    analysisManager->FillNtupleDColumn(fGeometryID, fGeometryAbsZCol, vol->absolutePosition.z());

    int nPoints = 5000;
    fGeomXs.clear();
    fGeomYs.clear();
    fGeomZs.clear();

    for (int pointNum=0; pointNum<nPoints; pointNum++) {
      G4ThreeVector randPos = vol->GenerateRandomPointInside();
      fGeomXs.push_back(randPos.x());
      fGeomYs.push_back(randPos.y());
      fGeomZs.push_back(randPos.z());
    }

    analysisManager->AddNtupleRow(fGeometryID);
  }
}


// Fill primaries tree
void PaleoSimOutputManager::FillPrimariesTreeEvent() {
  if (fPrimariesID < 0) return;
  if (fPrimaryPdgID.empty()) return;

  auto* analysisManager = G4RootAnalysisManager::Instance();

  analysisManager->FillNtupleIColumn(fPrimariesID, fPrimaryEventIDCol, fPrimaryEventID);
  analysisManager->FillNtupleDColumn(fPrimariesID, fPrimaryMuonThetaCol, fPrimaryMuonTheta);
  analysisManager->FillNtupleDColumn(fPrimariesID, fPrimaryMuonPhiCol, fPrimaryMuonPhi);
  analysisManager->FillNtupleDColumn(fPrimariesID, fPrimaryMuonSlantCol, fPrimaryMuonSlant);

  analysisManager->AddNtupleRow(fPrimariesID);
}


void PaleoSimOutputManager::FillMINTreeEvent() {
  if (fMINID < 0) return;
  if (fMINEventMultiplicity == 0) return;

  auto* analysisManager = G4RootAnalysisManager::Instance();

  analysisManager->FillNtupleIColumn(fMINID, fMINEventIDCol, fMINEventID);
  analysisManager->FillNtupleIColumn(fMINID, fMINMultiplicityCol, fMINEventMultiplicity);

  analysisManager->AddNtupleRow(fMINID);
}


// Fill neutron tally tree
void PaleoSimOutputManager::FillNeutronTallyTreeEvent() {
  if (fNeutronTallyID < 0) return;
  if (fNeutronEntryMultiplicity == 0) return;

  auto* analysisManager = G4RootAnalysisManager::Instance();

  analysisManager->FillNtupleIColumn(fNeutronTallyID, fNeutronTallyEventIDCol, fNeutronTallyEventID);
  analysisManager->FillNtupleIColumn(fNeutronTallyID, fNeutronTallyMultiplicityCol, fNeutronEntryMultiplicity);

  analysisManager->AddNtupleRow(fNeutronTallyID);
}


// Fill secondary capture tree
void PaleoSimOutputManager::FillSecondaryCaptureTreeEvent() {
  if (fSecondaryCaptureID < 0) return;

  auto* analysisManager = G4RootAnalysisManager::Instance();

  analysisManager->FillNtupleIColumn(fSecondaryCaptureID, fSecondaryCaptureEventIDCol, fSecondaryCaptureEventID);

  analysisManager->AddNtupleRow(fSecondaryCaptureID);
}

int PaleoSimOutputManager::PushRecoil(int pdg, int parentPdg, double energy, const G4ThreeVector& position,
                                      const G4ThreeVector& direction, double time, int processType, int processSubType,
                                      int volumeNumber, int getTrack, int parentRecoilIndex) {
  RecoilEntry entry;
  entry.pdg = pdg;
  entry.parentPdg = parentPdg;
  entry.energy = energy;
  entry.position = position;
  entry.direction = direction;
  entry.time = time;
  entry.processType = processType;
  entry.processSubType = processSubType;
  entry.volumeNumber = volumeNumber;
  entry.getTrack = getTrack;
  entry.parentRecoilIndex = parentRecoilIndex;

  fStagedRecoils.push_back(entry);

  //Index of this entry among the event's staged recoils
  return static_cast<int>(fStagedRecoils.size()) - 1;
}

int PaleoSimOutputManager::PushParticle(const ParticleRecord& entry) {
  fStagedParticles.push_back(entry);
  return static_cast<int>(fStagedParticles.size()) - 1;
}


int PaleoSimOutputManager::PushInteraction(const InteractionRecord& entry) {
  fStagedInteractions.push_back(entry);
  return static_cast<int>(fStagedInteractions.size()) - 1;
}

//Identify protons and ordinary positively charged nuclei
bool PaleoSimOutputManager::IsIon(int pdg) {
  return pdg == 2212 || (pdg >= 1000000000 && pdg < 1010000000 && (pdg / 10000) % 1000 > 0);
}


//Assign physical particle identities and damage ownership
void PaleoSimOutputManager::AssignDamageOwnership() {
  for (int i = 0; i < static_cast<int>(fStagedParticles.size()); i++) {
    auto& particle = fStagedParticles[i];

    //Default: a new physical particle
    particle.physicalIndex = i;
    particle.damageOwnerIndex = IsIon(particle.pdg) ? i : -1;

    //Particles entering or originating in the crystal
    if (particle.creationInteractionIndex < 0) continue;

    const auto& interaction = GetInteraction(particle.creationInteractionIndex);
    const auto& projectile = GetParticle(interaction.projectileIndex);

    //Continuation of an existing physical nucleus
    if (interaction.survivingProjectileIndex == i) {
      particle.physicalIndex = projectile.physicalIndex;
      particle.damageOwnerIndex = projectile.damageOwnerIndex;
    }

    //Displaced lattice nucleus inherits the parent ion's damage group
    else if (interaction.survivingTargetIndex == i && particle.isLatticeRecoil) {
      if (projectile.damageOwnerIndex >= 0) {
        particle.damageOwnerIndex = projectile.damageOwnerIndex;
      }
    }
  }
}

//Identify elastic nuclear scattering
bool PaleoSimOutputManager::IsElasticInteraction(const InteractionRecord& interaction) {
  return (interaction.processType == fHadronic && interaction.processSubType == fHadronElastic) ||
         (interaction.processType == fElectromagnetic && interaction.processSubType == fCoulombScattering);
}


//Identify interactions requiring explicit recoil track splitting
void PaleoSimOutputManager::IdentifyTrackSplits() {
  for (auto& interaction : fStagedInteractions) {

    //Only lattice recoil tracks require splitting under our default damage model
    const auto& projectile = GetParticle(interaction.projectileIndex);
    if (!projectile.isLatticeRecoil) continue;

    //Identify nuclear reactions, decays and de-excitations
    bool isNonelastic = interaction.processType == fHadronic && !IsElasticInteraction(interaction);
    bool isDecay = interaction.processType == fDecay;

    if (!isNonelastic && !isDecay) continue;

    interaction.requiresSplit = true;

    //Preserve ancestral collisions within the lattice recoil cascade
    int particleIndex = interaction.projectileIndex;

    while (particleIndex >= 0) {
      const auto& particle = GetParticle(particleIndex);
      if (particle.creationInteractionIndex < 0) break;

      auto& creation = GetInteraction(particle.creationInteractionIndex);
      const auto& parent = GetParticle(creation.projectileIndex);

      //Stop at the beginning of the lattice recoil cascade
      if (!parent.isLatticeRecoil) break;

      creation.requiresSplit = true;
      particleIndex = creation.projectileIndex;
    }
  }
}

void PaleoSimOutputManager::BuildDamageSegments() {
  std::vector<int> activeSegments(fStagedParticles.size(), -1);

  for (int i = 0; i < static_cast<int>(fStagedInteractions.size()); i++) {
    auto& interaction = GetInteraction(i);
    const auto& projectile = GetParticle(interaction.projectileIndex);

    //Terminate the active segment at a preserved interaction
    if (projectile.isLatticeRecoil && interaction.requiresSplit) {
      int segmentIndex = activeSegments.at(interaction.projectileIndex);

      if (segmentIndex < 0) {
        G4Exception("BuildDamageSegments", "DAMAGE001", FatalException, "Missing active damage segment");
      }

      auto& segment = fDamageSegments.at(segmentIndex);
      segment.endEnergy = interaction.incomingEnergy;
      segment.endInteractionIndex = i;
      interaction.endingDamageSegmentIndex = segmentIndex;
      activeSegments[interaction.projectileIndex] = -1;

      //Start a continuation segment if the projectile survives
      int survivorIndex = interaction.survivingProjectileIndex;
      if (survivorIndex >= 0) {
        const auto& survivor = GetParticle(survivorIndex);
        bool sameTrack = survivorIndex == interaction.projectileIndex;

        DamageSegment continuation;
        continuation.particleIndex = survivorIndex;
        continuation.startInteractionIndex = i;
        continuation.startEnergy = sameTrack ? interaction.outgoingProjectileEnergy : survivor.initialEnergy;
        continuation.direction = sameTrack ? interaction.outgoingProjectileDirection : survivor.initialDirection;
        continuation.position = interaction.position;
        continuation.time = interaction.time;

        activeSegments[survivorIndex] = fDamageSegments.size();
        fDamageSegments.push_back(continuation);
      }
    }

    //Ordinary lattice cascade descendants are handled internally by TRIM
    if (projectile.isLatticeRecoil && !interaction.requiresSplit) continue;

    //Record standalone vacancies
    if (interaction.survivingTargetIndex < 0) {
      if (interaction.potentialVacancy) {
        DamageSegment vacancy;
        vacancy.startInteractionIndex = i;
        vacancy.position = interaction.position;
        vacancy.time = interaction.time;
        vacancy.potentialVacancy = true;
        fDamageSegments.push_back(vacancy);
      }
      continue;
    }

    //Start a segment for an explicitly retained lattice target
    const auto& target = GetParticle(interaction.survivingTargetIndex);
    if (!target.isLatticeRecoil) continue;

    DamageSegment segment;
    segment.particleIndex = interaction.survivingTargetIndex;
    segment.startInteractionIndex = i;
    segment.startEnergy = target.initialEnergy;
    segment.position = target.initialPosition;
    segment.direction = target.initialDirection;
    segment.time = target.initialTime;
    segment.potentialVacancy = interaction.potentialVacancy;

    activeSegments[segment.particleIndex] = fDamageSegments.size();
    fDamageSegments.push_back(segment);
  }
}

bool PaleoSimOutputManager::IsIndependentIon(int particleIndex) const {
  const auto& particle = GetParticle(particleIndex);
  return IsIon(particle.pdg) && particle.physicalIndex == particleIndex && particle.damageOwnerIndex == particleIndex;
}

void PaleoSimOutputManager::SelectRecoilParticles() {
  std::vector<bool> keep(fStagedParticles.size(), false);

  //Keep independent physical ions
  for (int i = 0; i < static_cast<int>(fStagedParticles.size()); i++) {
    if (IsIndependentIon(i)) keep[i] = true;
  }

  //Keep projectiles needed for preserved interactions and standalone vacancies
  for (const auto& interaction : fStagedInteractions) {
    if (interaction.requiresSplit) keep[interaction.projectileIndex] = true;
  }

  for (const auto& segment : fDamageSegments) {
    if (segment.particleIndex < 0) {
      keep[GetInteraction(segment.startInteractionIndex).projectileIndex] = true;
    }
  }

  //Retain ancestry of selected particles
  for (int i = static_cast<int>(fStagedParticles.size()) - 1; i >= 0; i--) {
    if (!keep[i]) continue;
    int parentIndex = GetParticle(i).parentIndex;
    if (parentIndex >= 0) keep[parentIndex] = true;
  }

  //Assign output indices
  fParticleToRecoilIndex.assign(fStagedParticles.size(), -1);

  for (int i = 0; i < static_cast<int>(fStagedParticles.size()); i++) {
    if (!keep[i]) continue;
    fParticleToRecoilIndex[i] = fRecoilParticleIndices.size();
    fRecoilParticleIndices.push_back(i);
  }
}

int PaleoSimOutputManager::GetAttachmentSegmentIndex(int interactionIndex) const {
  if (interactionIndex < 0) return -1;
  return GetInteraction(interactionIndex).attachmentSegmentIndex;
}

void PaleoSimOutputManager::AssignSpatialAttachments() {
  fParticleAttachmentSegmentIndex.assign(fStagedParticles.size(), -1);
  std::vector<int> currentAttachments(fStagedParticles.size(), -1);

  for (auto& interaction : fStagedInteractions) {
    int projectileIndex = interaction.projectileIndex;
    int attachment = currentAttachments[projectileIndex];

    //Override the inherited attachment at a preserved collision
    if (interaction.endingDamageSegmentIndex >= 0) {
      attachment = interaction.endingDamageSegmentIndex;
    }

    interaction.attachmentSegmentIndex = attachment;

    //Assign creation and current attachments to secondary particles
    for (int index : interaction.secondaryIndices) {
      fParticleAttachmentSegmentIndex[index] = attachment;
      currentAttachments[index] = attachment;
    }

    //Update the attachment of a continuing projectile
    if (interaction.survivingProjectileIndex == projectileIndex) {
      currentAttachments[projectileIndex] = attachment;
    }
  }
}

//Temporary diagnostic output for staged event records
void PaleoSimOutputManager::PrintStagedEvent() const {
  if (fStagedInteractions.empty()) return;

  G4cout << "\n========== History " << fRecoilEventID << " ==========" << G4endl;
  G4cout << "Particles: " << fStagedParticles.size() << G4endl;
  G4cout << "Interactions: " << fStagedInteractions.size() << G4endl;

  G4cout << "\nPARTICLES" << G4endl;
  G4cout << "Index Parent Creation PDG Energy(eV) Lattice PhysicalID Owner" << G4endl;

  for (int i = 0; i < static_cast<int>(fStagedParticles.size()); i++) {
    const auto& p = fStagedParticles[i];

    G4cout << i << " " << p.parentIndex << " " << p.creationInteractionIndex << " ";
    G4cout << p.pdg << " " << p.initialEnergy/eV << " " << p.isLatticeRecoil << " ";
    G4cout << p.physicalIndex << " " << p.damageOwnerIndex << G4endl;
  }

  G4cout << "\nINTERACTIONS" << G4endl;
  G4cout << "Index Projectile Type Subtype Z A PreE(eV) Ein(eV) Eout(eV) SurvProj SurvTarget Vacancy Split Secondaries" << G4endl;

  for (int i = 0; i < static_cast<int>(fStagedInteractions.size()); i++) {
    const auto& r = fStagedInteractions[i];

    G4cout << i << " " << r.projectileIndex << " " << r.processType << " " << r.processSubType << " ";
    G4cout << r.targetZ << " " << r.targetA << " ";
    G4cout << r.preStepEnergy/eV << " " << r.incomingEnergy/eV << " " << r.outgoingProjectileEnergy/eV << " ";
    G4cout << r.survivingProjectileIndex << " " << r.survivingTargetIndex << " ";
    G4cout << r.potentialVacancy << " " << r.requiresSplit << " [";

    for (int index : r.secondaryIndices) {
      G4cout << index << " ";
    }

    G4cout << "]" << G4endl;
  }

  G4cout << "========================================\n" << G4endl;
}

// Fill recoil tree
void PaleoSimOutputManager::FillRecoilTreeEvent() {
  if (fRecoilID < 0) return;

  AssignDamageOwnership();
  IdentifyTrackSplits();
  BuildDamageSegments();
  SelectRecoilParticles();
  AssignSpatialAttachments();
  //PrintStagedEvent();

  for (int index : fRecoilParticleIndices) {
    const auto& particle = GetParticle(index);

    int parentIndex = -1;
    int parentPdg = 0;
    int processType = -1;
    int processSubType = -1;

    if (particle.parentIndex >= 0) {
      parentIndex = fParticleToRecoilIndex.at(particle.parentIndex);
      parentPdg = GetParticle(particle.parentIndex).pdg;
    }

    if (particle.creationInteractionIndex >= 0) {
      const auto& interaction = GetInteraction(particle.creationInteractionIndex);
      processType = interaction.processType;
      processSubType = interaction.processSubType;
    }

    fRecoilEventPDGCode.push_back(particle.pdg);
    fRecoilEventParentPDGCode.push_back(parentPdg);
    fRecoilEventEnergy.push_back(particle.initialEnergy);
    fRecoilEventX.push_back(particle.initialPosition.x());
    fRecoilEventY.push_back(particle.initialPosition.y());
    fRecoilEventZ.push_back(particle.initialPosition.z());
    fRecoilEventU.push_back(particle.initialDirection.x());
    fRecoilEventV.push_back(particle.initialDirection.y());
    fRecoilEventW.push_back(particle.initialDirection.z());
    fRecoilEventTime.push_back(particle.initialTime);
    fRecoilEventProcessType.push_back(processType);
    fRecoilEventProcessSubType.push_back(processSubType);
    fRecoilVolumeNumbers.push_back(particle.volumeNumber);
    fRecoilEventRecoilIndex.push_back(fParticleToRecoilIndex.at(index));
    fRecoilEventParentRecoilIndex.push_back(parentIndex);
    fRecoilEventIsLatticeRecoil.push_back(particle.isLatticeRecoil);
    fRecoilEventIsBookkeeper.push_back(!IsIndependentIon(index));
    fRecoilEventAttachmentSegmentIndex.push_back(fParticleAttachmentSegmentIndex.at(index));
  }

  fNRecoils = fRecoilParticleIndices.size();
  if (fNRecoils == 0) return;

  auto* analysisManager = G4RootAnalysisManager::Instance();
  analysisManager->FillNtupleIColumn(fRecoilID, fRecoilEventIDCol, fRecoilEventID);
  analysisManager->FillNtupleIColumn(fRecoilID, fRecoilNRecoilsCol, fNRecoils);
  analysisManager->AddNtupleRow(fRecoilID);
  FillDamageTreeEvent();
}

void PaleoSimOutputManager::FillDamageTreeEvent() {
  if (fDamageID < 0) return;

  auto* analysisManager = G4RootAnalysisManager::Instance();

  for (int i = 0; i < static_cast<int>(fDamageSegments.size()); i++) {
    const auto& segment = fDamageSegments[i];
    const auto& start = GetInteraction(segment.startInteractionIndex);

    int pdg = 0;
    int ownerIndex = -1;

    if (segment.particleIndex >= 0) {
      const auto& particle = GetParticle(segment.particleIndex);
      pdg = particle.pdg;
      ownerIndex = particle.damageOwnerIndex;
    }
    else {
      //Standalone vacancy
      ownerIndex = GetParticle(start.projectileIndex).damageOwnerIndex;
      if (ownerIndex < 0) ownerIndex = start.projectileIndex;
    }

    int recoilIndex = ownerIndex >= 0 ? fParticleToRecoilIndex.at(ownerIndex) : -1;

    if (recoilIndex < 0) {
      G4Exception("FillDamageTreeEvent", "DAMAGE002", FatalException, "Missing damage owner in recoilTree");
    }

    bool isInterrupted = segment.endInteractionIndex >= 0;
    G4ThreeVector endPosition;

    if (isInterrupted) {
      endPosition = GetInteraction(segment.endInteractionIndex).position;
    }

    int targetZ = segment.potentialVacancy ? start.targetZ : -1;
    int targetA = segment.potentialVacancy ? start.targetA : -1;

    int col = 0;
    analysisManager->FillNtupleIColumn(fDamageID, col++, fRecoilEventID);
    analysisManager->FillNtupleIColumn(fDamageID, col++, i);
    analysisManager->FillNtupleIColumn(fDamageID, col++, recoilIndex);
    analysisManager->FillNtupleIColumn(fDamageID, col++, pdg);
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.startEnergy);
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.endEnergy);
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.position.x());
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.position.y());
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.position.z());
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.direction.x());
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.direction.y());
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.direction.z());
    analysisManager->FillNtupleDColumn(fDamageID, col++, segment.time);
    analysisManager->FillNtupleIColumn(fDamageID, col++, start.volumeNumber);
    analysisManager->FillNtupleIColumn(fDamageID, col++, segment.potentialVacancy);
    analysisManager->FillNtupleIColumn(fDamageID, col++, targetZ);
    analysisManager->FillNtupleIColumn(fDamageID, col++, targetA);
    analysisManager->FillNtupleIColumn(fDamageID, col++, GetAttachmentSegmentIndex(segment.startInteractionIndex));
    analysisManager->FillNtupleIColumn(fDamageID, col++, isInterrupted);
    analysisManager->FillNtupleDColumn(fDamageID, col++, endPosition.x());
    analysisManager->FillNtupleDColumn(fDamageID, col++, endPosition.y());
    analysisManager->FillNtupleDColumn(fDamageID, col++, endPosition.z());
    analysisManager->FillNtupleIColumn(fDamageID, col++, start.processType);
    analysisManager->FillNtupleIColumn(fDamageID, col++, start.processSubType);

    analysisManager->AddNtupleRow(fDamageID);
  }
}

void PaleoSimOutputManager::ClearPrimariesTreeEvent() {
  fPrimaryEventID = -1;
  fPrimaryPdgID.clear();
  fPrimaryEnergy.clear();
  fPrimaryX.clear();
  fPrimaryY.clear();
  fPrimaryZ.clear();
  fPrimaryPx.clear();
  fPrimaryPy.clear();
  fPrimaryPz.clear();
  //CUSTOM_GENERATOR_HOOK
  //Clear/reset vars here
}


void PaleoSimOutputManager::ClearMINTreeEvent() {
  fMINEventMultiplicity = 0;
  fMINEventAngleRelMuon.clear();
  fMINEventEnergy.clear();
  fMINEventDistanceToMuonTrack.clear();
}


void PaleoSimOutputManager::ClearNeutronTallyTreeEvent() {
  fNeutronTallyEventID = -1;
  fNeutronEntryMultiplicity = 0;
  fNeutron_entryEnergy.clear();
  fNeutron_entryX.clear();
  fNeutron_entryY.clear();
  fNeutron_entryZ.clear();
  fNeutron_entryU.clear();
  fNeutron_entryV.clear();
  fNeutron_entryW.clear();
  fNeutron_angle.clear();
  fNeutron_distance.clear();
  fNeutronTallyVolumeNumbers.clear();
  fPrevNeutronTallyVolumeNumbers.clear();
}


void PaleoSimOutputManager::ClearSecondaryCaptureTreeEvent() {
  fSecondaryCaptureEventID = -1;
  fSecondary_entryPDG.clear();
  fSecondary_entryEnergy.clear();
  fSecondary_entryX.clear();
  fSecondary_entryY.clear();
  fSecondary_entryZ.clear();
  fSecondary_entryU.clear();
  fSecondary_entryV.clear();
  fSecondary_entryW.clear();
  fSecondary_creationZ.clear();
}

void PaleoSimOutputManager::ClearRecoilTreeEvent() {
  fRecoilEventID = -1;
  fNRecoils = 0;
  fRecoilEventPDGCode.clear();
  fRecoilEventParentPDGCode.clear();
  fRecoilEventEnergy.clear();
  fRecoilEventX.clear();
  fRecoilEventY.clear();
  fRecoilEventZ.clear();
  fRecoilEventU.clear();
  fRecoilEventV.clear();
  fRecoilEventW.clear();
  fRecoilEventTime.clear();
  fRecoilEventProcessType.clear();
  fRecoilEventProcessSubType.clear();
  fRecoilVolumeNumbers.clear();
  fRecoilEventIsLatticeRecoil.clear();
  fRecoilEventIsBookkeeper.clear();
  fRecoilEventAttachmentSegmentIndex.clear();
  fRecoilEventRecoilIndex.clear();
  fRecoilEventParentRecoilIndex.clear();
  fStagedRecoils.clear();
  fStagedParticles.clear();
  fStagedInteractions.clear();
  fDamageSegments.clear();
  fRecoilParticleIndices.clear();
  fParticleToRecoilIndex.clear();
  fParticleAttachmentSegmentIndex.clear();
}


void PaleoSimOutputManager::WriteVRMLGeometry(const G4String& vrmlFilename) {
  setenv("G4VRMLFILE_FILE_NAME", vrmlFilename.c_str(), 1);

  auto* visManager = new G4VisExecutive();
  visManager->SetVerboseLevel(0);
  visManager->Initialize();

  auto* ui = G4UImanager::GetUIpointer();
  ui->ApplyCommand("/vis/open VRML2FILE");
  ui->ApplyCommand("/vis/scene/create");
  ui->ApplyCommand("/vis/drawVolume");
  ui->ApplyCommand("/vis/viewer/flush");
  ui->ApplyCommand("/vis/sceneHandler/flush");

  delete visManager;
}