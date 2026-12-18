#include <filesystem>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
extern "C" {
#include "data/disc_data.h"
}

namespace fs=std::filesystem;
int main(int argc,char** argv) {
    if (argc!=2) return 1;
    fs::path base=argv[1];
    auto entry=[](bool secret,bool alternate) {
        for (auto& r:disc_data.stages)
            if (r.stage.level==1 && r.stage.secret==secret && r.stage.route_second==alternate)
                return r;
        throw std::runtime_error("Missing route music");
    };
    auto package=[&](int index,const char* dest) {
        std::ifstream manifest(base/"tracks.csv");
        std::string line;
        std::getline(manifest,line);
        while (std::getline(manifest,line)) {
            std::istringstream row(line);
            std::string field;
            if (!std::getline(row,field,',') || std::stoi(field)!=index) continue;
            for (int i=0;i<4;++i) std::getline(row,field,',');
            int offset;
            if (!(row>>offset) || offset!=0) throw std::runtime_error("Expected full CD track");
            fs::copy_file(base/field,dest,fs::copy_options::overwrite_existing);
            return;
        }
        throw std::runtime_error("Missing CD audio");
    };
    if (entry(true,true).track!=entry(true,false).track) throw std::runtime_error("Different boss tracks");
    auto voices=[&](DiscStage record,const char* name) {
        char file[32];
        std::snprintf(file,sizeof file,"adpcm.%02x.adpcm",unsigned(record.adpcm));
        auto path=base.parent_path()/"adpcm"/file;
        if (fs::file_size(path)!=65536) throw std::runtime_error("Invalid ADPCM bank");
        fs::copy_file(path,name,fs::copy_options::overwrite_existing);
    };
    voices(entry(false,false),"town.adpcm");
    voices(entry(true,false),"courtyard.adpcm");
    voices(entry(true,true),"bridge.adpcm");
    package(entry(false,false).track,"town.flac");
    package(entry(true,false).track,"battle.flac");
}
