#include "cmd.h"

using namespace NIBR;

namespace CMDARGS_FIELDEXPORT {
    std::string inp_fname;
    std::string out_fname;
    std::vector<std::string> field_name_list;
    bool skipWritingFieldName = false;

    int numberOfThreads     =  0;
    std::string verbose     = "info";
    bool force              = false;
}

using namespace CMDARGS_FIELDEXPORT;

static void exportSurfaceFields()
{

    NIBR::Surface surf;
    if (!readSurface(surf,inp_fname,true)) return;

    // Find the requested fields
    std::vector<const NIBR::SurfaceField*> fields;

    for (const auto& name : field_name_list) {

        const NIBR::SurfaceField* found = NULL;
        for (const auto& field : surf.fields) {
            if (field.name == name) found = &field;
        }

        if (found == NULL) {
            disp(MSG_ERROR,"Field \"%s\" was not found", name.c_str());
            return;
        }

        if (!fields.empty() && (fields[0]->owner != found->owner)) {
            disp(MSG_ERROR,"All fields should belong either to vertices or to faces");
            return;
        }

        fields.push_back(found);
    }

    FILE* out = fopen(out_fname.c_str(),"wb");
    if (out == NULL) {
        disp(MSG_ERROR,"Can't write output file: %s", out_fname.c_str());
        return;
    }

    if (!skipWritingFieldName) {
        for (const auto* field : fields) {
            if (field->dimension == 1) {
                fprintf(out, "%s ", field->name.c_str());
            } else {
                for (int d = 0; d < field->dimension; d++) fprintf(out, "%s_dim_%d ", field->name.c_str(), d);
            }
        }
        fprintf(out, "\n");
    }

    const int N = (fields[0]->owner == NIBR::FACE) ? surf.nf : surf.nv;

    for (int n = 0; n < N; n++) {
        for (const auto* field : fields) {
            for (int d = 0; d < field->dimension; d++) {
                if (field->fdata != NULL) fprintf(out, "%6.6f ", field->fdata[n][d]);
                if (field->idata != NULL) fprintf(out, "%d ",    field->idata[n][d]);
            }
        }
        fprintf(out, "\n");
    }

    fclose(out);
}

void run_fieldExport()
{
    parseCommon(numberOfThreads,verbose);
    if (!parseForceOutput(out_fname,force,{inp_fname})) return;

    if (!ensureVTKorTRX(inp_fname)) return;

    if (isSurfaceFile(inp_fname)) {
        exportSurfaceFields();
        return;
    }

    bool isTrx = (getFileExtension(inp_fname) == "trx");
    NIBR::TractogramReader tractogram(inp_fname, false, isTrx);
    if (!tractogram.isReady()) return;
    
    std::vector<NIBR::TractogramField> fields;

    NIBR::TractogramOwnerType owner = OWNER_NOTSET;
    
    for (size_t fieldNo=0; fieldNo<field_name_list.size(); fieldNo++) {
        
        auto field = readTractogramField(tractogram,field_name_list[fieldNo]);
        
        if (field.data!=NULL) {
            
            if (owner==OWNER_NOTSET) 
                owner = field.owner;
            else if (owner!=field.owner) {
                disp(MSG_ERROR,"All fields should be either POINT or STREAMLINE");
                for (std::vector<NIBR::TractogramField>::iterator it=fields.begin(); it!=fields.end(); it++) {
                    clearField(*it,tractogram);
                }
                clearField(field,tractogram);
                return;
            }
                
            fields.push_back(field);
        } else {
            disp(MSG_WARN,"Ignoring %s, which does not exist in the tractogram",field_name_list[fieldNo].c_str());
        }

    }
    
    size_t N = fields.size();
        
    if (N>0) {
        
        FILE *out;

        out = fopen(out_fname.c_str(),"wb");

        char buffer[256];
        
        if (skipWritingFieldName==false) {
            for (std::vector<NIBR::TractogramField>::iterator it=fields.begin(); it!=fields.end(); it++) {
                
                if (it->dimension==1) {
                    sprintf(buffer, "%s ", it->name.c_str()); 
                    fwrite(buffer, sizeof(char), strlen(buffer), out);
                } else {
                    for (int d=0; d<it->dimension; d++) {
                        sprintf(buffer, "%s_dim_%d ", it->name.c_str(), d); 
                        fwrite(buffer, sizeof(char), strlen(buffer), out);
                    }
                }
            }
            sprintf(buffer, "\n"); fwrite(buffer, sizeof(char), strlen(buffer), out);
        }

        auto cumLen = tractogram.getNumberOfPoints();
        
        if (owner==POINT_OWNER){
            for (size_t s=0; s<tractogram.numberOfStreamlines; s++) {
                uint32_t len = cumLen[s+1] - cumLen[s];
                for (uint32_t l=0; l<len; l++) {
                    for (std::vector<NIBR::TractogramField>::iterator it=fields.begin(); it!=fields.end(); it++) {
                        for (int d=0; d<it->dimension; d++) {
                            if (it->datatype==FLOAT32_DT) {sprintf(buffer, "%6.6f ",((float***)(it->data))[s][l][d]); fwrite(buffer, sizeof(char), strlen(buffer), out);}
                            if (it->datatype==INT32_DT)   {sprintf(buffer, "%d ",     ((int***)(it->data))[s][l][d]); fwrite(buffer, sizeof(char), strlen(buffer), out);}
                        }
                    }    
                    sprintf(buffer, "\n"); fwrite(buffer, sizeof(char), strlen(buffer), out);
                }
            }
        }
        
        if (owner==STREAMLINE_OWNER){
            for (size_t i=0; i<tractogram.numberOfStreamlines; i++) {
                for (std::vector<NIBR::TractogramField>::iterator it=fields.begin(); it!=fields.end(); it++) {
                    for (int d=0; d<it->dimension; d++) {
                        if (it->datatype==FLOAT32_DT) {sprintf(buffer, "%6.6f ",((float**)(it->data))[i][d]); fwrite(buffer, sizeof(char), strlen(buffer), out);}
                        if (it->datatype==INT32_DT)   {sprintf(buffer, "%d ",     ((int**)(it->data))[i][d]); fwrite(buffer, sizeof(char), strlen(buffer), out);}
                    }
                }    
                sprintf(buffer, "\n"); fwrite(buffer, sizeof(char), strlen(buffer), out);
            }
        }
        
        
        fclose(out);

        for (auto& field : fields) clearField(field,tractogram);
        
    } else {
        NIBR::disp(MSG_ERROR,"Field(s) not found");
    }
    
}

void fieldExport(CLI::App* app)
{
    app->description("exports fields from a tractogram (.trx or .vtk) or a surface mesh (.vtk) to a .csv file");
    
    app->add_option("<input>",               inp_fname,             "Input tractogram (.trx, .vtk) or surface mesh (.vtk)")
        ->required()
        ->check(CLI::ExistingFile);        
    
    app->add_flag("--skipFieldNames,-s",     skipWritingFieldName,  "Skip writing of field names in the first row of output");
    
    app->add_option("--fields",              field_name_list,       "Names of the fields to export that are separated with comma, e.g., field1,field2,field4 ")
        ->required()
        ->delimiter(',');

    app->add_option("<output_file>",         out_fname,             "Output file name (.csv). Each row has the values of a point, streamline, vertex or face, separated with spaces.")
        ->required();

    app->add_option("--verbose, -v",         verbose,               "Verbose level. Options are \"quiet\",\"fatal\",\"error\",\"warn\",\"info\" and \"debug\". Default=info");
    app->add_flag("--force, -f",             force,                 "Force overwriting of existing file");
    
    app->callback(run_fieldExport);

}
