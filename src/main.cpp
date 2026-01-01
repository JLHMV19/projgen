#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>

struct Options{
    std::string projectName;
    std::filesystem::path baseDir;
};

//funcion para leer los archivos de plantillas
std::string readFile(const std::filesystem::path& path){
    std::ifstream file(path);
    if(!file){
        throw std::runtime_error("Cannot open file: " + path.string());
    }

    return std::string(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );
}  

//funcion para remplazar con el contenido de las plantillas
void replaceAll(std::string& content,
                const std::string& from,
                const std::string& to){
    size_t pos = 0;
    while((pos = content.find(from, pos)) != std::string::npos){
        content.replace(pos, from.length(), to);
        pos += to.length(); 
    }
}


bool parseArgument(int argc, char** argv, Options& opts){
    namespace fs = std::filesystem; 

    //se comprueba si el comando existe
    if(argc < 2){
        std::cerr << "Usage: projgen <project_name> [--output <path>]\n";
        return false;
    }

    //se definen valores para la estructura
    opts.projectName = argv[1];
    opts.baseDir = fs::current_path(); 

    //se comprueba el input de --output
    for(int i = 2; i < argc; i++){
        std::string arg = argv[i];

        if(arg == "--output"){
            if(i + 1 >= argc){
                std::cerr << "Error: --output requires a path\n";
                return false;
            }
            opts.baseDir = argv[i + 1];
            i++;
        }
        else{
            std::cerr << "Unknow option: " << arg << "\n";
            return false;
        }
    }
    return true;
}

bool createProject(const Options& opt){
    namespace fs = std::filesystem;

    //se definen las ubicaciones de los directorios
    fs::path projectDir = opt.baseDir / opt.projectName;
    fs::path srcDir = projectDir / "src";

    //se comprueba si existe el directorio
    if(fs::exists(projectDir)){
        std::cerr << "Error: directory " << projectDir << " already exists \n";
        return false;
    }

    try{
        //se crean los directorios ya definidos
        fs::create_directories(srcDir);
        
        //se preparan las plantillas
        fs::path templateDir = fs::current_path() / "templates" / "basic";

                std::cout << "current_path(): " << fs::current_path() << "\n";
        std::cout << "templateDir: " << templateDir << "\n";

        //se escogen las plantillas
        std::string cmaketpl = readFile(templateDir / "CMakeLists.txt.in");
        std::string maintpl = readFile(templateDir / "main.cpp.in");

        //se remplazan los placeholders
        replaceAll(cmaketpl, "{{PROJECT_NAME}}", opt.projectName);
        replaceAll(maintpl, "{{PROJECT_NAME}}", opt.projectName);

        //se crean los archivos
        std::ofstream cmakefile(projectDir / "CMakeLists.txt");
        std::ofstream mainFile(srcDir / "main.cpp");

        //se escribe mediante la plantilla
        cmakefile << cmaketpl;
        mainFile << maintpl;

    }catch(const fs::filesystem_error& e){
        std::cerr << "Error: FileSystem error: " << e.what() << "\n";
        return false; 
    }
    return true; 
}


int main(int argc, char** argv){
    Options opt;

    if(!parseArgument(argc, argv, opt)){
        return 1;
    }

    std::cout << "Creating project: " << opt.projectName
              << "into: " << opt.baseDir << "\n";

    if(!createProject(opt)){
        return true;
    }

    return 0; 
}