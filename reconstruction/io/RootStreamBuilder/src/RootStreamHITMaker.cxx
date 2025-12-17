#include "CaloHit/CaloHitContainer.h"
#include "EventInfo/EventInfoContainer.h"
#include "TruthParticle/TruthParticleContainer.h"
#include "CaloHit/CaloHitConverter.h"
#include "EventInfo/EventInfoConverter.h"
#include "TruthParticle/TruthParticleConverter.h"
#include "EventInfo/SeedConverter.h"
#include "TTree.h"
#include "RootStreamHITMaker.h"
#include "GaugiKernel/EDM.h"
#include "G4Kernel/CaloPhiRange.h"

using namespace SG;
using namespace Gaugi;

RootStreamHITMaker::RootStreamHITMaker( std::string name ) : 
  IMsgService(name),
  Algorithm()
{
  declareProperty( "InputEventKey"           , m_inputEventKey="Events"                );
  declareProperty( "InputTruthKey"           , m_inputTruthKey="Particles"             );
  declareProperty( "InputHitsKey"            , m_inputHitsKey="Hits"                   );
  declareProperty( "InputSeedsKey"           , m_inputSeedsKey="Seeds"                 );
  declareProperty( "OutputEventKey"          , m_outputEventKey="EventInfo"            );
  declareProperty( "OutputTruthKey"          , m_outputTruthKey="Particles"            );
  declareProperty( "OutputHitsKey"           , m_outputHitsKey="Hits"                  );
  declareProperty( "OutputSeedsKey"          , m_outputSeedsKey="Seeds"                );

  declareProperty( "OutputLevel"             , m_outputLevel=1                         );
  declareProperty( "NtupleName"              , m_ntupleName="CollectionTree"           );
  declareProperty( "OnlyRoI"                 , m_onlyRoI=false                         );
  declareProperty( "EtaWindow"               , m_etaWindow=0.6                         );
  declareProperty( "PhiWindow"               , m_phiWindow=0.6                         );
  declareProperty( "KeepCells"               , m_cellHashes={}                         );                 
}

RootStreamHITMaker::~RootStreamHITMaker()
{;}

StatusCode RootStreamHITMaker::initialize()
{
  CHECK_INIT();
  setMsgLevel(m_outputLevel);
  return StatusCode::SUCCESS;
}

StatusCode RootStreamHITMaker::bookHistograms( SG::EventContext &ctx ) const
{
  auto store = ctx.getStoreGateSvc();

  std::vector<xAOD::CaloHit_t             > container_hits;
  std::vector<xAOD::EventInfo_t           > container_event;
  std::vector<xAOD::TruthParticle_t       > container_truth;
  std::vector<xAOD::Seed_t                > container_seeds;

  store->cd();
  TTree *tree = new TTree(m_ntupleName.c_str(), "");
  
  if (!m_outputEventKey.empty())
      tree->Branch( ("EventInfoContainer_"+m_outputEventKey).c_str()     , &container_event     );
  if (!m_outputSeedsKey.empty())
      tree->Branch( ("SeedContainer_"+m_outputSeedsKey).c_str()          , &container_seeds     );
  if (!m_outputTruthKey.empty())
      tree->Branch( ("TruthParticleContainer_"+m_outputTruthKey).c_str() , &container_truth     );
  
  tree->Branch( ("CaloHitContainer_"+m_outputHitsKey).c_str()        , &container_hits      );
  
  store->add( tree );
  return StatusCode::SUCCESS;
}

StatusCode RootStreamHITMaker::pre_execute( EventContext &/*ctx*/ ) const { return StatusCode::SUCCESS; }
StatusCode RootStreamHITMaker::execute( EventContext &/*ctx*/, const G4Step * /*step*/ ) const { return StatusCode::SUCCESS; }
StatusCode RootStreamHITMaker::execute( EventContext &ctx, int /*evt*/ ) const { return StatusCode::SUCCESS; }
StatusCode RootStreamHITMaker::finalize() { return StatusCode::SUCCESS; }
StatusCode RootStreamHITMaker::post_execute( EventContext &/*ctx*/ ) const { return StatusCode::SUCCESS; }
StatusCode RootStreamHITMaker::fillHistograms( EventContext &ctx ) const { return serialize(ctx); }

template <class T>
void RootStreamHITMaker::InitBranch(TTree* fChain, std::string branch_name, T* param) const
{
  std::string bname = branch_name;
  if (fChain->GetAlias(bname.c_str()))
      bname = std::string(fChain->GetAlias(bname.c_str()));

  if (!fChain->FindBranch(bname.c_str()) ) {
    return;
  }
  fChain->SetBranchStatus(bname.c_str(), 1.);
  fChain->SetBranchAddress(bname.c_str(), param);
}

StatusCode RootStreamHITMaker::serialize( EventContext &ctx ) const
{
  auto store = ctx.getStoreGateSvc();
  store->cd();
  TTree *tree = store->tree(m_ntupleName);
 
  std::vector<xAOD::CaloHit_t           > *container_hits       = nullptr;
  std::vector<xAOD::EventInfo_t         > *container_event      = nullptr;
  std::vector<xAOD::Seed_t              > *container_seeds      = nullptr;
  std::vector<xAOD::TruthParticle_t     > *container_truth      = nullptr;

  if (!m_outputEventKey.empty()) 
      InitBranch( tree, ("EventInfoContainer_"+m_outputEventKey).c_str()     , &container_event     );
  if (!m_outputSeedsKey.empty()) 
      InitBranch( tree, ("SeedContainer_"+m_outputSeedsKey).c_str()          , &container_seeds     );
  if (!m_outputTruthKey.empty()) 
      InitBranch( tree, ("TruthParticleContainer_"+m_outputTruthKey).c_str() , &container_truth     );
  
  InitBranch( tree, ("CaloHitContainer_"+m_outputHitsKey).c_str()        , &container_hits      );

  // --- 1. Event Info (Optional) ---
  if( !m_inputEventKey.empty() ) {
    SG::ReadHandle<xAOD::EventInfoContainer> event(m_inputEventKey, ctx);
    if( event.isValid() ){
        xAOD::EventInfo_t event_t;
        xAOD::EventInfoConverter cnv;
        cnv.convert( (**event.ptr()).front(), event_t);
        if (container_event) container_event->push_back(event_t);
    }
  }
  
  // --- 2. Seeds (Optional) ---
  if( !m_inputSeedsKey.empty() ) {
    SG::ReadHandle<xAOD::SeedContainer> container( m_inputSeedsKey, ctx );
    if( container.isValid() ) {
        for (const auto seed : **container.ptr() ){
          xAOD::Seed_t seed_t;
          xAOD::SeedConverter cnv;
          cnv.convert( seed, seed_t );
          if (container_seeds) container_seeds->push_back(seed_t);
        }
    }
  }
  
  // --- 3. Calo Hits (Mandatory) ---
  {
    SG::ReadHandle<xAOD::CaloHitContainer> container(m_inputHitsKey, ctx);
    if( !container.isValid() ) {
        MSG_FATAL("It's not possible to read the xAOD::CaloHitContainer" );
    }

    float etot = 0.0;
    int debug_print_count = 0;
    
    std::cout << ">>> DEBUG: Processing hits..." << std::endl;

    for (const auto hit : **container.ptr() ){
         
      xAOD::CaloHit_t hit_t;
      xAOD::CaloHitConverter hit_cnv;
      hit_cnv.convert(hit, hit_t);
      
      if (container_hits) container_hits->push_back(hit_t);
      
      // FIX: Treat edep() as a simple float
      float hit_energy = hit->edep();
      etot += hit_energy;
      
      // DEBUG: If we find ANY non-zero energy, print it!
      if (hit_energy > 0.0001 && debug_print_count < 10) {
          std::cout << ">>> DEBUG HIT! E=" << hit_energy << " MeV at Eta=" << hit->eta() << std::endl;
          debug_print_count++;
      }
    }
    
    std::cout << ">>> DEBUG: Total Event Energy: " << etot << " MeV" << std::endl;
  }

  // --- 4. Truth Particles (Optional) ---
  if( !m_inputTruthKey.empty() ) {
    SG::ReadHandle<xAOD::TruthParticleContainer> container( m_inputTruthKey, ctx );
    if( container.isValid() ) {
        for (const auto par : **container.ptr() ){
          xAOD::TruthParticle_t par_t;
          xAOD::TruthParticleConverter cnv;
          cnv.convert( par, par_t );
          if (container_truth) container_truth->push_back(par_t);
        }
    }
  }
  
  tree->Fill();

  delete container_hits;
  delete container_event;
  delete container_truth;
  delete container_seeds;

  return StatusCode::SUCCESS;
}