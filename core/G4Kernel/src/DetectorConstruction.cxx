#include "G4Kernel/DetectorConstruction.h"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4Box.hh" // CHANGED: We need Box, not Tubs
#include "G4Tubs.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4GlobalMagFieldMessenger.hh"
#include "G4AutoDelete.hh"
#include "G4SystemOfUnits.hh"
#include "G4RegionStore.hh"
#include "G4ProductionCuts.hh"

// Helper for generic region retrieval
G4Region* DetectorConstruction::GetRegion( std::string name ){
  auto reg = G4RegionStore::GetInstance()->GetRegion(name);
  return reg ? reg : new G4Region(name);
}

G4ThreadLocal G4GlobalMagFieldMessenger* DetectorConstruction::m_magFieldMessenger = nullptr;

DetectorConstruction::DetectorConstruction(std::string name)
 : IMsgService(name), G4VUserDetectorConstruction(), m_checkOverlaps(true)
{
  // We keep these declarations so the Python script doesn't crash when trying to set them
  declareProperty( "UseMagneticField", m_useMagneticField=false ); 
  declareProperty( "CutOnPhi", m_cutOnPhi=false ); // <--- ADD THIS LINE BACK
  declareProperty( "OutputLevel", m_outputLevel=0 ); 
}

DetectorConstruction::~DetectorConstruction() {;}

void DetectorConstruction::AddVolume(std::string region, int plates, std::string absorberMaterial,
                                     std::string gapMaterial, int nofLayers, double absoThickness,
                                     double gapThickness, double rMin, double rMax, double zSize,
                                     double x, double y, double z, double electronCut,
                                     double positronCut, double gammaCut, double photonCut)
{
    // We ignore the standard volume list for this specific dosimetry test.
    // The geometry is hardcoded in Construct().
}

void DetectorConstruction::DefineMaterials()
{
  G4NistManager* nistManager = G4NistManager::Instance();
  
  // Define Water for Dosimetry
  nistManager->FindOrBuildMaterial("G4_WATER");
  nistManager->FindOrBuildMaterial("G4_AIR");
  
  // Print materials to check
  G4cout << *(G4Material::GetMaterialTable()) << G4endl;
}

G4VPhysicalVolume* DetectorConstruction::Construct()
{
  DefineMaterials();

  // 1. Define The World (Air)
  G4Material* worldMat = G4Material::GetMaterial("G4_AIR");
  
  // World Size: 2x2x2 meters
  G4VSolid* worldS = new G4Box("World", 1.0*m, 1.0*m, 1.0*m); 

  G4LogicalVolume* worldLV = new G4LogicalVolume(worldS, worldMat, "World");

  G4VPhysicalVolume* worldPV = new G4PVPlacement(
                 0, G4ThreeVector(), worldLV, "World", 0, false, 0, m_checkOverlaps);

  // 2. Define The Water Phantom (40x40x40 cm)
  G4Material* waterMat = G4Material::GetMaterial("G4_WATER");
  
  // G4Box takes "Half-Lengths", so 20cm = 40cm total width
  G4VSolid* phantomS = new G4Box("PhantomBox", 20*cm, 20*cm, 20*cm);

  G4LogicalVolume* phantomLV = new G4LogicalVolume(phantomS, waterMat, "PhantomLV");

  // Place it in the center of the world
  new G4PVPlacement(
                 0, G4ThreeVector(0,0,0), phantomLV, "PhantomPV", worldLV, false, 0, m_checkOverlaps);

  // 3. Make it "Sensitive"
  // We attach it to a Region named "Calorimeter" so Lorenzetti tracks the energy.
  auto region = GetRegion("Calorimeter"); // Standard name often used in config
  region->AddRootLogicalVolume(phantomLV);
  
  // Set cuts (thresholds) for the region to ensure accurate dosimetry
  G4ProductionCuts* cuts = new G4ProductionCuts();
  cuts->SetProductionCut(0.1*mm, "gamma");
  cuts->SetProductionCut(0.1*mm, "e-");
  cuts->SetProductionCut(0.1*mm, "e+");
  cuts->SetProductionCut(0.1*mm, "proton");
  region->SetProductionCuts(cuts);

  MSG_INFO("constructed 40x40x40 cm Water Phantom");

  return worldPV;
}

void DetectorConstruction::ConstructSDandField(){
  // Magnetic field is usually OFF for standard dosimetry
}