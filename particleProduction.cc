//Main Program
#include "G4RunManagerFactory.hh"
#include "G4UImanager.hh"
#include "G4TransportationManager.hh"
#include "Randomize.hh"

#include "PaleoSimDetectorConstruction.hh"
#include "PaleoSimPrimaryGeneratorAction.hh"
#include "PaleoSimActionInitialization.hh"
#include "PaleoSimPhysicsList.hh"
#include "PaleoSimMessenger.hh"
#include "PaleoSimGeometryMessenger.hh"
#include "PaleoSimOutputManager.hh"
#include "PaleoSimCmdLineParser.hh"
#include "TRandom.h"
#include "TROOT.h"

#include "time.h"
#include <unistd.h>

/*
To-do before v1.0 release
  - Some source write to shared messenger from every worker: SetMeiHimeFluxNormalization, SetCRYAltitude/Latitude/Norm
    (SCT covered below). Restrict writes to one thread (e.g. IsMetadataThread helper)
  - GeometryMessenger ComputeMissingCoordinates (lines 409, 412): absolute <-> relative position ignores parent
    rotation; wrong for off-center children of rotated volumes (affects point sampling, IsPointInside, geometry tree)
  - headerTree needs updating - include seed, more macro args
  - Add run time display at least to end of run, if not estimate of sim time updated every 100(?) events
  - GenerateRandomPointInside gives false fatal error if 1000th try succeeds
  - Add option for loading CRY file into memory
  - Remove H5 stuff from CMake or figure out how to reimplement with parallel. I think an external converter is better
    The main reason I wanted h5 support was to READ h5 CRY files if we want random sampling, but we scrapped that.
  - Update macros using removed /output/setRecoilTreeVolumes (leibstadt_cry, leibstadt_neutrons, sct_thrower, ambe,
    conus_cry); ambe and conus_cry list multiple volumes
  - Validate recoilTree/damageTree output; run a case with an interrupted lattice cascade to exercise
    split/continuation/attachment code
  - Document damage model approximations: PreE as reaction end energy, crystal surface escape/re-entry,
    potentialVacancy below 25 eV and binding energy offset, dE/dx extrapolated below 100 eV with 5 eV tracking threshold
  - Cleanup: unused preStepEnergy/incomingDirection, empty BeginOfRun stub, unreachable isLatticeRecoil check in
    BuildDamageSegments, indentation
  - Update documentation (incl. setRecoilTreeVolume, setDamageTreeStatus, recoilTree/damageTree columns)
  - Append units to output branches
  - Could have a 'cellNum' argument for volumes, and then potentially track multiple cells with recoils (currently
    restricted to one recoil volume), tallies, etc., or store cellNum -> volumeName map in header tree
  - Check MUTE code
  - radiogenic decay source
  - add fission
  - Make recoilTree vector based
  - General clean up
  - Tagged release!
Low-priority projects
  - Energy deposition tree
  - Do we care about mu- vs. mu+ in meiHime & mute?
  - Error checking on parameters for RGBA in geometry file
  - Refactor messenger class to make less messy
*/

int main(int argc, char** argv) {
  ROOT::EnableThreadSafety();
	std::vector<std::string> vars = {
			"G4ENSDFSTATEDATA",
			"G4LEVELGAMMADATA",
			"G4RADIOACTIVEDATA",
			"G4NEUTRONHPDATA",
			"G4LEDATA",
			"G4PARTICLEXSDATA",
			"G4PIIDATA",
			"G4SAIDXSDATA",
			"G4ABLADATA",
			"G4REALSURFACEDATA",
		};
		for (const auto& var : vars) {
		const char* val = std::getenv(var.c_str());
		std::cout << var << ": " << (val ? val : "NOT SET") << std::endl;
	}

  //0. Parse command line
  auto parsedArgs = PaleoSimCommandLine::Parse(argc, argv);

  //Macro file
  std::string macroFilename;
  if (parsedArgs.find("macro") != parsedArgs.end()) {
      macroFilename = parsedArgs["macro"];
  } else {
      G4Exception("main", "NoMacro", FatalException, "Macro file is required.");
  }
  
  // 1. Deal with command line arguments
  if (parsedArgs.find("--seed") != parsedArgs.end()) {
    G4long seed = std::stol(parsedArgs["--seed"]);
    std::cout<<"Random seed is "<<seed<<std::endl;
    G4Random::setTheSeed(seed);
  }
  else{
    G4Random::setTheEngine(new CLHEP::RanecuEngine);
    G4long pid = getpid();
    time_t systime = time(nullptr);
    G4long seed = (systime << 16) ^ pid;    
    std::cout<<"Random seed is "<<seed<<std::endl;
    G4Random::setTheSeed(seed);
  }
  
  //Threading
  G4int nThreads = 1;
  if (parsedArgs.find("--nThreads") != parsedArgs.end()) {
    nThreads = std::stoi(parsedArgs["--nThreads"]);
  }

  //
  std::string outputFilename = "";
  if (parsedArgs.find("--outputFile") != parsedArgs.end()) {
    outputFilename = parsedArgs["--outputFile"];
  }

  // 2. Construct run manager
  auto* runManager = G4RunManagerFactory::CreateRunManager(G4RunManagerType::MTOnly);
  runManager->SetNumberOfThreads(nThreads);

  // 3. Messenger FIRST — must exist before reading macro
  auto* messenger = new PaleoSimMessenger();

  // 4a. Load main macro BEFORE creating detector
  G4UImanager* ui = G4UImanager::GetUIpointer();
  ui->ApplyCommand("/control/execute " + G4String(macroFilename));
  if (outputFilename != "") {
    messenger->SetOutputPath(outputFilename);
  }

  //4b. Load the geometry macro
  G4String geomMacro = messenger->GetGeometryMacroPath();
  auto* geoMessenger = new PaleoSimGeometryMessenger(messenger);
  if (!geomMacro.empty()) {
      G4UImanager::GetUIpointer()->ApplyCommand("/control/execute " + geomMacro);
  }
  else{
    G4Exception("main", "NoGeometryMacro", FatalException, "Geometry macro file is required.");
  }

  //5a. Check geometry for err
  geoMessenger->ValidateGeometry();

  //5b. Check for errors in macro files
  messenger->CheckForMacroErrors();

  // 6. Create detector, register
  auto* detector = new PaleoSimDetectorConstruction(*messenger);
  runManager->SetUserInitialization(detector);  

  // 7. Physics list
  runManager->SetUserInitialization(new PaleoSimPhysicsList(*messenger));

  // 8. Register actions (via ActionInitialization). Generator is built in here.
  runManager->SetUserInitialization(new PaleoSimActionInitialization(*messenger));

  // 9. Initialize run manager AFTER all setup is complete
  runManager->Initialize();  // or RunInitialization if directly used

  // 10. BeamOn loop (manual, from messenger)
  G4int nps = messenger->GetNPS();
  runManager->BeamOn(nps);

  // 11. Write geometry VRML if requested
  if (messenger->GetVRMLStatus()) { 
    G4String geoMacroPath = messenger->GetGeometryMacroPath();

    size_t dotPos = geoMacroPath.rfind(".");
    G4String vrmlFilename = (dotPos != G4String::npos)
        ? geoMacroPath.substr(0, dotPos) + ".wrl"
        : geoMacroPath + ".wrl";

    PaleoSimOutputManager outputManager(*messenger);
    outputManager.WriteVRMLGeometry(vrmlFilename);
  }

  // 12. Clean up
  delete runManager;
  delete messenger;
  return 0;
}