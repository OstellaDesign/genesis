#include "genesis_engine.h"
#include <QCoreApplication>
#include <algorithm>
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x); return 1; } } while(0)
int main(int argc,char** argv) {
    QCoreApplication app(argc,argv);
    genesis::Simulation sim;
    sim.setGridSize(9,8); sim.setRule(genesis::Rule::RULE_90); sim.setSeed(genesis::Seed::SINGLE_CELL);
    sim.step();
    for(int x=0;x<9;++x) CHECK(sim.grid()[9+x]==(x==3 || x==5));
    sim.step();
    for(int x=0;x<9;++x) CHECK(sim.grid()[18+x]==(x==2 || x==6));
    for(int n=0;n<20;++n) sim.step();
    CHECK(sim.grid().size()==72 && sim.generation()==22);
    sim.setGridSize(11,9);
    CHECK(sim.grid().size()==99 && sim.generation()==0);
    CHECK(sim.grid()[5]==1 && std::count(sim.grid().begin(),sim.grid().end(),1)==1);
    sim.step();
    for(int x=0;x<11;++x) CHECK(sim.grid()[11+x]==(x==4 || x==6));
    sim.setRule(genesis::Rule::LIFE); sim.setSeed(genesis::Seed::SINGLE_CELL); sim.step();
    CHECK(std::count(sim.grid().begin(),sim.grid().end(),1)==0);
    sim.setGridSize(11,9);
    CHECK(sim.generation()==1 && std::count(sim.grid().begin(),sim.grid().end(),1)==0);
    sim.setGridSize(13,11);
    CHECK(sim.grid().size()==143 && sim.generation()==0 && sim.grid()[5*13+6]==1);
    CHECK(std::count(sim.grid().begin(),sim.grid().end(),1)==1);
    sim.setRule(genesis::Rule::BRIANS_BRAIN); sim.setSeed(genesis::Seed::SINGLE_CELL);
    sim.step(); CHECK(std::count(sim.grid().begin(),sim.grid().end(),2)==1);
    sim.step(); CHECK(std::count(sim.grid().begin(),sim.grid().end(),2)==0);
    for(auto rule:{genesis::Rule::LS_KOCH_SNOWFLAKE,genesis::Rule::RD_CORAL,genesis::Rule::DLA_CENTER}) {
        sim.setGridSize(32,24); sim.setRule(rule); sim.step();
        CHECK(sim.grid().size()==768 && sim.generation()==1);
        sim.setGridSize(16,12);
        CHECK(sim.grid().size()==192 && sim.generation()==0);
        if(rule==genesis::Rule::DLA_CENTER) CHECK(sim.grid()[6*16+8]!=0);
        sim.step();
        CHECK(sim.grid().size()==192 && sim.generation()==1);
        CHECK(std::any_of(sim.grid().begin(),sim.grid().end(),[](uint8_t cell){return cell!=0;}));
    }
    sim.setGridSize(96,96);
    sim.setRule(genesis::Rule::RD_CORAL);
    sim.setSeed(genesis::Seed::SINGLE_CELL, 459);
    sim.step();
    const auto seeded = sim.grid();
    sim.reset(); sim.step();
    CHECK(seeded == sim.grid());
    sim.setSeed(genesis::Seed::SINGLE_CELL, 460);
    sim.step();
    CHECK(seeded != sim.grid());
    std::puts("PASS: Rule 90 reference rows, Life death, Brian states, family resize/reset");
}
