#include "scrapper.h"
#include <fstream>
#include <iterator>
#include <http/pugixml.hpp>

#define PICOJSON_USE_RVALUE_REFERENCE 0
#include <http/picojson.h>

// Warning: DEV_ID_SCREENSCRAPPER and DEV_PASS_SCREENSCRAPPER credentials should be created independently, 
// and not included in the github repository. I define them into dev_credentials.h and add it to .gitignore
#include "dev_credentials.h"

/* Las credenciales de DESARROLLADOR de ScreenScraper (devid/devpassword, que no
 * son la cuenta del usuario) se pueden definir en salvia.cfg mediante
 * scrapDevId / scrapDevPass.  Asi se pueden cambiar sin recompilar.  Si estan
 * vacias se usan las compiladas en dev_credentials.h. */
static std::string scrapDevId() {
	const std::string& v = CfgLoader::configMain[cfg::scrapDevId].valueStr;
	return v.empty() ? DEV_ID_SCREENSCRAPPER : v;
}
static std::string scrapDevPass() {
	const std::string& v = CfgLoader::configMain[cfg::scrapDevPass].valueStr;
	return v.empty() ? DEV_PASS_SCREENSCRAPPER : v;
}


volatile LONG Scrapper::scrapping = 0;
ScrapStatus Scrapper::g_status;
HANDLE Scrapper::hMainThread = NULL;
FilePackage Scrapper::filePackage;
HANDLE Scrapper::hEventPausa = NULL;

Scrapper::Scrapper(){
	InterlockedExchange(&scrapping, 0);
	cargarEquivalencias(Constant::getAppDir() + ROUTE_SCRAP_TRANSLATIONS);
	// El tercer parametro a FALSE (nace cerrado/rojo)
	hEventPausa = CreateEvent(NULL, TRUE, FALSE, NULL);
	if (hEventPausa == NULL) {
        // Esto te dirá el código de error exacto de Windows si falla
        DWORD error = GetLastError(); 
        LOG_DEBUG("Error crítico al crear el evento: %d", error);
    }
}

Scrapper::~Scrapper(){
}

bool Scrapper::isScrapping(){
	return InterlockedExchangeAdd(&scrapping, 0) == 1;
}

/* -------------------------------------------------------------------------
 * Busqueda de juegos (jeuRecherche) para elegir el resultado correcto.
 * ------------------------------------------------------------------------- */
namespace {
struct SearchParams {
	std::string name;
	int systemId;
	long generation;
};

CRITICAL_SECTION g_searchCs;
bool g_searchCsInit = false;
bool g_searchRunning = false;
volatile LONG g_searchCancelled = 0;
volatile LONG g_searchGeneration = 0;
volatile LONG g_searchVersion = 0;
std::vector<ScrapSearchResult> g_searchResults;

DWORD WINAPI searchThread(LPVOID lpParam){
	SearchParams* params = static_cast<SearchParams*>(lpParam);
	const long myGeneration = params ? params->generation : -1;
	std::vector<ScrapSearchResult> results;
	if (params){
		CurlClient downloader;
		std::string response;
		float progress = 0.0f;
		const std::string url = "https://api.screenscraper.fr/api2/jeuRecherche.php?devid=" +
			downloader.escape(scrapDevId()) + "&devpassword=" + downloader.escape(scrapDevPass()) +
			"&softname=salvia&output=xml&recherche=" + downloader.escape(params->name) +
			"&systemeid=" + Constant::TipoToStr(params->systemId);
		if (downloader.fetchUrl(url, response, &progress)){
			pugi::xml_document doc;
			if (doc.load_string(response.c_str())){
				pugi::xml_node jeux = doc.child("Data").child("jeux");
				int count = 0;
				for (pugi::xml_node jeu = jeux.child("jeu"); jeu && count < 20; jeu = jeu.next_sibling("jeu")){
					if (InterlockedExchangeAdd(&g_searchCancelled, 0) == 1) break;
					const int id = jeu.attribute("id").as_int();
					if (id <= 0) continue;
					std::string chosen, chosenRegion;
					for (pugi::xml_node nom = jeu.child("noms").child("nom"); nom; nom = nom.next_sibling("nom")){
						const std::string region = nom.attribute("region").value();
						const std::string value = nom.child_value();
						if (region == "eu"){ chosen = value; chosenRegion = region; break; }
						if (chosen.empty()){ chosen = value; chosenRegion = region; }
					}
					if (chosen.empty()) chosen = params->name;
					ScrapSearchResult r;
					r.id = id;
					r.name = chosen;
					r.region = chosenRegion;
					r.system = jeu.child("systeme").child_value();
					// Portada/miniatura: box-2D > box-2D-side > ss > sstitle
					int bestScore = 999;
					for (pugi::xml_node media = jeu.child("medias").child("media"); media; media = media.next_sibling("media")){
						const std::string type = media.attribute("type").value();
						int score = 999;
						if (type == "box-2D") score = 0;
						else if (type == "box-2D-side") score = 1;
						else if (type == "ss") score = 2;
						else if (type == "sstitle") score = 3;
						if (score < bestScore){
							bestScore = score;
							r.thumbUrl = media.child_value();
						}
					}
					results.push_back(r);
					count++;
				}
			}
		}

		// Publicar la lista en cuanto termina el XML: el usuario ve los
		// resultados ya, sin esperar a que descarguen las miniaturas.
		EnterCriticalSection(&g_searchCs);
		if (myGeneration == InterlockedExchangeAdd(&g_searchGeneration, 0) &&
		    InterlockedExchangeAdd(&g_searchCancelled, 0) == 0){
			g_searchResults = results;
			InterlockedIncrement(&g_searchVersion);
		}
		LeaveCriticalSection(&g_searchCs);

		// Descargar miniaturas en segundo plano, actualizando el resultado
		// ya publicado. Asi "Buscar y elegir" nunca se queda en "Buscando...".
		for (std::size_t i = 0; i < results.size() && i < 6; i++){
			if (InterlockedExchangeAdd(&g_searchCancelled, 0) == 1) break;
			if (results[i].thumbUrl.empty()) continue;
			std::string img;
			float imgProgress = 0.0f;
			std::string thumbUrl = results[i].thumbUrl;
			thumbUrl += (thumbUrl.find('?') == std::string::npos ? "?" : "&");
			thumbUrl += "maxheight=160";
			if (!downloader.fetchUrl(thumbUrl, img, &imgProgress) || img.empty()) continue;
			EnterCriticalSection(&g_searchCs);
			if (myGeneration == InterlockedExchangeAdd(&g_searchGeneration, 0)){
				for (std::size_t j = 0; j < g_searchResults.size(); j++){
					if (g_searchResults[j].id == results[i].id){
						g_searchResults[j].thumbData.swap(img);
						break;
					}
				}
				InterlockedIncrement(&g_searchVersion);
			}
			LeaveCriticalSection(&g_searchCs);
		}
		delete params;
	}
	EnterCriticalSection(&g_searchCs);
	if (myGeneration == InterlockedExchangeAdd(&g_searchGeneration, 0)){
		if (InterlockedExchangeAdd(&g_searchCancelled, 0) == 1){
			g_searchResults.clear();
		}
		g_searchRunning = false;
		InterlockedIncrement(&g_searchVersion);
	}
	LeaveCriticalSection(&g_searchCs);
	LOG_INFO("Search: fin (%d resultados)%s\n", (int)results.size(),
		InterlockedExchangeAdd(&g_searchCancelled, 0) == 1 ? " cancelada" : "");
	return 0;
}
} // namespace

bool Scrapper::StartSearchAsync(const std::string& name, int systemId){
	if (!g_searchCsInit){
		InitializeCriticalSection(&g_searchCs);
		g_searchCsInit = true;
	}
	EnterCriticalSection(&g_searchCs);
	const bool busy = g_searchRunning;
	LeaveCriticalSection(&g_searchCs);
	if (busy || name.empty() || systemId <= 0) return false;

	SearchParams* params = new SearchParams();
	params->name = name;
	params->systemId = systemId;
	params->generation = InterlockedIncrement(&g_searchGeneration);
	InterlockedExchange(&g_searchCancelled, 0);
	EnterCriticalSection(&g_searchCs);
	g_searchRunning = true;
	g_searchResults.clear();
	LeaveCriticalSection(&g_searchCs);
	LOG_INFO("Search: inicio '%s' (sistema %d)\n", name.c_str(), systemId);

	HANDLE h = CreateThread(NULL, 0, searchThread, params, CREATE_SUSPENDED, NULL);
	if (!h){
		EnterCriticalSection(&g_searchCs);
		g_searchRunning = false;
		LeaveCriticalSection(&g_searchCs);
		delete params;
		return false;
	}
	Constant::setup_and_run_thread(h, IO_THREAD, false);
	return true;
}

void Scrapper::CancelSearch(){
	InterlockedIncrement(&g_searchGeneration);
	InterlockedExchange(&g_searchCancelled, 1);
	if (g_searchCsInit){
		EnterCriticalSection(&g_searchCs);
		g_searchRunning = false;
		g_searchResults.clear();
		LeaveCriticalSection(&g_searchCs);
	}
	LOG_INFO("Search: cancelacion solicitada\n");
}

bool Scrapper::IsSearching(){	if (!g_searchCsInit) return false;
	EnterCriticalSection(&g_searchCs);
	const bool ret = g_searchRunning;
	LeaveCriticalSection(&g_searchCs);
	return ret;
}

bool Scrapper::GetSearchResults(std::vector<ScrapSearchResult>& out, bool& finished, long* version){
	if (!g_searchCsInit){
		out.clear();
		finished = true;
		if (version) *version = 0;
		return true;
	}
	EnterCriticalSection(&g_searchCs);
	out = g_searchResults;
	finished = !g_searchRunning;
	if (version) *version = InterlockedExchangeAdd(&g_searchVersion, 0);
	LeaveCriticalSection(&g_searchCs);
	return finished;
}

/*
* Llamada desde el menu
*/
void Scrapper::StartScrappingAsync(std::vector<ConfigEmu>& emu, ScrapperConfig cfg) {
	if (InterlockedCompareExchange((LONG*)&scrapping, 1, 0) == 0){
		InterlockedExchange(&CurlClient::g_abortScrapping, 0);
		ScrapParams* params = new ScrapParams();
		params->emu = emu;
		params->cfg = cfg;
		hMainThread  = CreateThread(NULL, 0, mainScrapThread, params, CREATE_SUSPENDED, NULL);
		if (hMainThread) {
			Constant::setup_and_run_thread(hMainThread, IO_THREAD, false);
		}
	}
}

DWORD WINAPI Scrapper::mainScrapThread(LPVOID lpParam) {
	ScrapParams* params = (ScrapParams*)lpParam;
	Scrapper scrapper;
	SafeDownloadQueue dwQueue;
	InterlockedExchange(&scrapping, 1);
	g_status.procesados = 0;
	// Lanzamos el consumidor de imagenes
	HANDLE hImgThread = CreateThread(NULL, 0, imageDownloaderThread, &dwQueue, CREATE_SUSPENDED, NULL);
    if (!hImgThread) {
		return 1;
	}
	Constant::setup_and_run_thread(hImgThread, IO_THREAD, false);

	// Ejecutamos el scrapper (Productor)
	for (std::size_t i=0; i < params->emu.size(); i++){
		//Si hay que abortar, salimos inmediatamente
		if (InterlockedExchangeAdd(&CurlClient::g_abortScrapping, 0) == 1) {
			break;
		}
		LOG_DEBUG("Hilo Principal: Descargando para el sistema %s\n", params->emu[i].name.c_str());
		scrapper.scrapSystem(params->emu[i], params->cfg, dwQueue);

		/* Antes de cargar el images.bin del siguiente sistema hay que dejar que
		 * terminen las descargas de este: el hilo de imagenes escribe en el
		 * filePackage global, y si se recarga para otro sistema las imagenes
		 * pendientes acabarian en el paquete equivocado (juegos sin portada). */
		if (i + 1 < params->emu.size()){
			for (;;){
				if (InterlockedExchangeAdd(&CurlClient::g_abortScrapping, 0) == 1) break;
				if (dwQueue.idle()) break;
				SDL_Delay(20);
			}
		}
	}

	// Finalizacion
	dwQueue.setFinished();
	WaitForSingleObject(hImgThread, INFINITE);
	CloseHandle(hImgThread);
	delete params;
	InterlockedExchange(&scrapping, 0);
	g_status.abortType = ABORT_SCRAP_END;
	return 0;
}

// Lambda interna para unificar la comprobación de existencia
bool Scrapper::archivoExiste(const std::string& rutaBase, const std::string& sufijo, bool saveToBin, bool esMetadata) {
	dirutil dir;
	std::string rutaCompleta = rutaBase + sufijo;
	if (saveToBin) {
		std::size_t tam;
		std::string rutaRelativa = getRelativeDir(rutaCompleta);
		return esMetadata ? !filePackage.GetFileText(rutaRelativa).empty() 
							: filePackage.GetFile(rutaRelativa, tam) != nullptr;
	}
	return dir.fileExists(rutaCompleta.c_str());
};

bool Scrapper::userAuthenticated(){
	//https://api.screenscraper.fr/api2/ssuserInfos.php?devid=xxx&devpassword=yyy&softname=zzz&output=xml&ssid=retretete&sspassword=123456Asd
	
	CurlClient downloader;
	const std::string user = CfgLoader::configMain[cfg::scrapUser].valueStr;
	const std::string pass = CfgLoader::configMain[cfg::scrapPass].valueStr;
	const std::string urlBase = "https://api.screenscraper.fr/api2/ssuserInfos.php";
	const std::string fullUrl = urlBase + "?devid=" + downloader.escape(scrapDevId()) +"&devpassword=" + downloader.escape(scrapDevPass()) 
		+ "&softname=salvia&output=xml&ssid=" + downloader.escape(user) + "&sspassword=" + downloader.escape(pass);
	std::string response;
	float downloadProgress = 0.0f;

	if (downloader.fetchUrl(fullUrl, response, &downloadProgress)) {
		return downloader.getLastHttpCode() == 200;
	}
	return false;
}

/* Nombre manual para scrapear: <juego>.scrapname junto al ROM. */
static std::string readScrapNameOverride(const std::string& romPath){
	if (romPath.empty() || romPath[0] == '@') return "";
	dirutil dir;
	const std::string path = dir.getFolder(romPath) + Constant::getFileSep() +
		dir.getFileNameNoExt(romPath) + ".scrapname";
	std::ifstream f(path.c_str(), std::ios::binary);
	if (!f.is_open()) return "";
	std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
	if (s.size() >= 3 && (unsigned char)s[0] == 0xEF && (unsigned char)s[1] == 0xBB && (unsigned char)s[2] == 0xBF)
		s.erase(0, 3);
	while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ' || s.back() == '\t')) s.pop_back();
	const std::size_t first = s.find_first_not_of(" \t\r\n");
	return first == std::string::npos ? std::string() : s.substr(first);
}

/**
*
*/
int Scrapper::scrapSystem(ConfigEmu& emulatorCfg, ScrapperConfig& scrapperConfig, SafeDownloadQueue& dwQueue, bool onlyCount) {
	dirutil dir;
	std::string romsdir = dir.getPathPrefix(emulatorCfg.rom_directory, CfgLoader::configMain[cfg::roms_path].valueStr);
	std::string assetsdir = dir.getPathPrefix(emulatorCfg.assets);

	if (assetsdir.at(assetsdir.length() - 1) != Constant::tempFileSep[0]) {
        assetsdir += Constant::tempFileSep[0];
    } 

	CurlClient downloader;
	int sistema = 0;
	std::vector<unique_ptr<FileProps> > files;
	int counterFiles = 0;
	// Filtro de extensiones
	std::string extFilter = " " + emulatorCfg.rom_extension;
    extFilter = Constant::replaceAll(extFilter, " ", ".");

	// Obtener ID de sistema
	std::vector<std::string> sistemaSplit = Constant::splitChar(emulatorCfg.system, '_');
	if (sistemaSplit.size() > 0) {
		sistema = Constant::strToTipo<int>(sistemaSplit[0]);
	} else {
		return counterFiles;
	}

	// Configuracion de rutas
	ScraperResult resultado;
	resultado.snapdir = assetsdir + ASSETS_DIR[ASSETS_SS];
	resultado.titledir = assetsdir + ASSETS_DIR[ASSETS_TITLE];
	resultado.boxdir = assetsdir + ASSETS_DIR[ASSETS_BOX];
	resultado.sinopsisdir = assetsdir + ASSETS_DIR[ASSETS_SINOPSIS];
	CfgLoader::configMain[cfg::packedImages].getPropValue(resultado.saveToBin);
	if (resultado.saveToBin){
		std::string parentFolder = dir.getPathPrefix(emulatorCfg.assets);
		if (!dir.dirExists(parentFolder.c_str())) 
			dir.createDirRecursive(parentFolder.c_str());

		std::string packetAssetsFile = dir.getPathPrefix(emulatorCfg.assets + Constant::getFileSep() + SCRAPPING_DAT);
		filePackage.Load(packetAssetsFile);
	} else {
		// Creacion de directorios
		if (!onlyCount && !dir.dirExists(resultado.snapdir.c_str())) dir.createDirRecursive(resultado.snapdir.c_str());
		if (!onlyCount && !dir.dirExists(resultado.titledir.c_str())) dir.createDirRecursive(resultado.titledir.c_str());
		if (!onlyCount && !dir.dirExists(resultado.boxdir.c_str())) dir.createDirRecursive(resultado.boxdir.c_str());
		if (!onlyCount && !dir.dirExists(resultado.sinopsisdir.c_str())) dir.createDirRecursive(resultado.sinopsisdir.c_str());
	}

	if (emulatorCfg.menu_directory_recursive || emulatorCfg.menu_show_directories){
		dir.listFilesRecursive(romsdir.c_str(), files, extFilter, true, false);
	} else {
		dir.listFiles(romsdir.c_str(), files, extFilter, true, false);
	}

	std::string urlBase, fullUrl;

	for (std::size_t i = 0; i < files.size(); i++) {
		FileProps* file = files.at(i).get();
		LOG_DEBUG("Obteniendo fichero %s\n", dir.getFileName(file->filename).c_str());

		/* Scrapeo de un solo juego: ignoramos el resto de ficheros del sistema. */
		if (!scrapperConfig.onlyFile.empty()){
			std::string want = dir.getFileName(scrapperConfig.onlyFile);
			std::string have = dir.getFileName(file->filename);
			Constant::lowerCase(&want);
			Constant::lowerCase(&have);
			if (want != have) continue;
		}

		resultado.clear();
		resultado.filenameNoExt = dir.getFileNameNoExt(file->filename);

		const std::string filename = Constant::getFileSep() + resultado.filenameNoExt ;
		// Validación unificada de tipos de scraping
		if (!scrapperConfig.forceRepack &&
			((scrapperConfig.scrapArtType == SCRAP_NO_SCREENSHOT && archivoExiste(resultado.snapdir, filename + ".png", resultado.saveToBin))
			|| (scrapperConfig.scrapArtType == SCRAP_NO_BOX        && archivoExiste(resultado.boxdir, filename + ".png", resultado.saveToBin))
			|| (scrapperConfig.scrapArtType == SCRAP_NO_TITLE      && archivoExiste(resultado.titledir, filename + ".png", resultado.saveToBin))
			|| (scrapperConfig.scrapArtType == SCRAP_NO_METADATA   && archivoExiste(resultado.sinopsisdir, filename + ".txt", resultado.saveToBin, true)))){
				LOG_DEBUG("Ya existe %s\n", dir.getFileName(file->filename).c_str());
				continue;
		}

		if (onlyCount){
			counterFiles++;
			continue;
		}	

		//Si hay que abortar, salimos inmediatamente
		if (InterlockedExchangeAdd(&CurlClient::g_abortScrapping, 0) == 1) {
			break;
		}

		actualizarProgreso(emulatorCfg.name.c_str(), resultado.filenameNoExt.c_str());

		ScraperAsk peticion;
		std::string response;
		float downloadProgress = 0.0f;
		peticion.regionPreferida = scrapperConfig.regionPreferida;
		peticion.lenguaPreferida = scrapperConfig.lenguaPreferida;
			
		// Limpiamos caracteres invalidos o textos entre parentesis, corchetes...
		const std::string overrideName = readScrapNameOverride(file->filename);
		peticion.romnameUnscaped = overrideName.empty()
			? Constant::limpiarNombreJuego(resultado.filenameNoExt)
			: overrideName;
		// Si el nombre de los ficheros viene en PascalCase o camelCase, la separamos con espacios 
		// para que tenga mayor probabilidad de encontrarse en screenscraper.fr
		Constant::separarCamelCase(peticion.romnameUnscaped);
		// Escapamos el nombre del juego al formato URL aceptado por curlib
		peticion.romname = downloader.escape(peticion.romnameUnscaped);
		
		if (scrapperConfig.origin == SC_SCREENCSRAPER){
			// URL base fuera del bucle para ahorrar CPU/RAM
			urlBase = "https://api.screenscraper.fr/api2/jeuInfos.php";
			std::string user = CfgLoader::configMain[cfg::scrapUser].valueStr;
			std::string pass = CfgLoader::configMain[cfg::scrapPass].valueStr;
			fullUrl = urlBase + "?devid=" + downloader.escape(scrapDevId()) +"&devpassword=" + downloader.escape(scrapDevPass()) 
				+ "&softname=salvia&output=xml&ssid=" + downloader.escape(user) + "&sspassword=" + downloader.escape(pass);
			fullUrl += "&systemeid=" + Constant::TipoToStr(sistema);
			if (scrapperConfig.gameId > 0){
				fullUrl += "&gameid=" + Constant::TipoToStr(scrapperConfig.gameId);
			} else {
				fullUrl +=  "&romtype=rom&romnom=" + peticion.romname;
			}
		} else if (scrapperConfig.origin == SC_THEGAMESDB){
			urlBase = "https://api.thegamesdb.net/v1/Games/ByGameName";
			urlBase += "?apikey=" + scrapperConfig.apiKeyTGDB;
			urlBase += "&" + downloader.escape("filter[platform]") + "=" + Constant::TipoToStr(gsTogdGameid[sistema]);
			urlBase += "&fields=overview";
			urlBase += "&name=";
			fullUrl = urlBase + peticion.romname;
		}
		#ifdef NET_DEBUG
		LOG_DEBUG("Buscando datos para: %s en url: %s\n", file->filename.c_str(), fullUrl.c_str());
		#endif

		if (downloader.fetchUrl(fullUrl, response, &downloadProgress)) {
			if (scrapperConfig.origin == SC_SCREENCSRAPER){
				procesarRespuestaScreenscraper(response, peticion, resultado);
			} else if (scrapperConfig.origin == SC_THEGAMESDB){
				peticion.apiKeyTGDB = scrapperConfig.apiKeyTGDB;
				procesarGamesDbConReintentos(urlBase, downloadProgress, peticion, resultado);
			}

			if (resultado.nombre.empty() && resultado.sinopsis.empty() && resultado.medias.empty()){
				LOG_WARN("Scraper: sin resultados para '%s' (sistema %d)\n",
					resultado.filenameNoExt.c_str(), sistema);
			}

			/* Re-scrapeo forzado: borrar SOLO los recursos que la nueva
			 * respuesta trae, en una sola reconstruccion del images.bin.
			 * Si la busqueda no encuentra nada, no se toca lo que ya habia. */
			if (scrapperConfig.forceRepack){
				std::vector<std::string> toRemove;
				std::map<std::string, t_media>::const_iterator mit;
				for (mit = resultado.medias.begin(); mit != resultado.medias.end(); ++mit){
					std::string dirBase = "";
					switch (mit->second.type){
						case MEDIA_TITLE: dirBase = resultado.titledir; break;
						case MEDIA_SS:    dirBase = resultado.snapdir; break;
						case MEDIA_BOX:   dirBase = resultado.boxdir; break;
						default: continue;
					}
					toRemove.push_back(dirBase + Constant::getFileSep() + resultado.filenameNoExt + ".png");
				}
				if (!resultado.sinopsis.empty()){
					toRemove.push_back(resultado.sinopsisdir + Constant::getFileSep() + resultado.filenameNoExt + ".txt");
				}

				if (resultado.saveToBin){
					std::vector<std::string> relativeNames;
					for (std::size_t r = 0; r < toRemove.size(); r++){
						relativeNames.push_back(getRelativeDir(toRemove[r]));
					}
					filePackage.RemoveFiles(relativeNames);
				} else {
					for (std::size_t r = 0; r < toRemove.size(); r++){
						dir.borrarArchivo(toRemove[r]);
					}
				}
			}

			guardarRecursos(dwQueue, resultado);
		} else {
			LOG_WARN("Scraper: fallo de red para '%s' (sistema %d)\n",
				resultado.filenameNoExt.c_str(), sistema);
		}
	}

	//Esperamos a que se descarguen todas las imagenes del sistema para continuar
	//if (resultado.saveToBin && !onlyCount && dwQueue.size() > 0){
	//	WaitForSingleObject(hEventPausa, INFINITE);
	//	std::string packetAssetsFile = dir.getPathPrefix(emulatorCfg.assets + Constant::getFileSep() + SCRAPPING_DAT);
	//	filePackage.SaveAs(packetAssetsFile);
	//	ResetEvent(hEventPausa);
	//}

	return counterFiles;
}

DWORD WINAPI Scrapper::imageDownloaderThread(LPVOID lpParam) {
    SafeDownloadQueue* queue = (SafeDownloadQueue*)lpParam;
    CurlClient downloader;
    DownloadTask task;

    // pop() bloqueará aquí hasta que haya una tarea o se llame a setFinished()
    while (queue->pop(task)) {
		// Comprobación de abortar (Windows Atomic)
        if (InterlockedExchangeAdd(&CurlClient::g_abortScrapping, 0) == 1) {
            break;
        }

        // Actualizar estado global
        EnterCriticalSection(&g_status.cs);
        g_status.remainingMedia = queue->size() + 1;
        LeaveCriticalSection(&g_status.cs);

        LOG_DEBUG("Descargando: %s\n", task.destPath.c_str());
		if (task.saveToBin){
			std::string contents;
			if (downloader.fetchUrl(task.url, contents, &task.downloadProgress) && contents.size() > 0){
				std::string relativeDir = getRelativeDir(task.destPath);
				LOG_DEBUG("Storing image to bin with relative dir: %s\n", relativeDir.c_str());
				filePackage.AddFileToDisk(relativeDir, reinterpret_cast<const unsigned char*>(contents.data()), contents.size(), "");
			} else {
				LOG_DEBUG("Image could not be saved: %s\n", task.url.c_str());
			}
		} else {
			downloader.fetchFile(task.url, task.destPath, &task.downloadProgress);
		}

		queue->taskDone();

        EnterCriticalSection(&g_status.cs);
        g_status.remainingMedia--;

		//if (g_status.remainingMedia == 0 && queue->size() == 0){
		//	//Reanudamos los otros sistemas y guardamos el binario con todas las imagenes si procede
		//	SetEvent(hEventPausa);
		//}
        LeaveCriticalSection(&g_status.cs);
    }

    LOG_DEBUG("Hilo de descarga finalizado\n");
    return 0;
}

/**
*
*/
void Scrapper::procesarRespuestaScreenscraper(std::string& xmlData, ScraperAsk& peticion, ScraperResult& resultado) {
	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_string(xmlData.c_str());
	xmlData.clear();

	if (!result) return;

	pugi::xml_node juego = doc.child("Data").child("jeu");

	// --- SECCION NOMBRE ---
	pugi::xml_node noms = juego.child("noms");
	for (pugi::xml_node_iterator it = noms.begin(); it != noms.end(); ++it) {
		const char* reg = it->attribute("region").value();
		// Priorizamos 'eu', si no, cualquier cosa es mejor que nada
		if (strcmp(reg, peticion.regionPreferida.c_str()) == 0) {
			// Encontramos el idioma ideal, lo guardamos y salimos del bucle
			resultado.nombre = it->child_value();
			break; 
		} 
		else if (strcmp(reg, "eu") == 0) {
			// Es ingles, lo guardamos como backup pero seguimos buscando por si aparece el preferido
			resultado.nombre = it->child_value();
		}
		else if (resultado.nombre.empty()) {
			// Si no hay nada aun, cogemos cualquier idioma que venga (primer backup)
			resultado.nombre = it->child_value();
		}
	}

	resultado.nombre = cleanUTF8(resultado.nombre);

	// --- SECCION SYNOPSIS CON IDIOMA PREFERENTE ---
	pugi::xml_node synopsis_root = juego.child("synopsis");
	for (pugi::xml_node_iterator it = synopsis_root.begin(); it != synopsis_root.end(); ++it) {
		const char* lang = it->attribute("langue").value();
    
		if (strcmp(lang, peticion.lenguaPreferida.c_str()) == 0) {
			// Encontramos el idioma ideal, lo guardamos y salimos del bucle
			resultado.sinopsis = it->child_value();
			break; 
		} 
		else if (strcmp(lang, DEFAULT_LANG.c_str()) == 0) {
			// Es ingles, lo guardamos como backup pero seguimos buscando por si aparece el preferido
			resultado.sinopsis = it->child_value();
		}
		else if (resultado.sinopsis.empty()) {
			// Si no hay nada aun, cogemos cualquier idioma que venga (primer backup)
			resultado.sinopsis = it->child_value();
		}
	}
	//resultado.sinopsis = cleanUTF8(resultado.sinopsis);
	// --- SECCION MEDIAS CON PRIORIDAD ---
	pugi::xml_node medias_root = juego.child("medias");

	for (pugi::xml_node_iterator it = medias_root.begin(); it != medias_root.end(); ++it) {
		const char* typeAttr = it->attribute("type").value();

		for (int i = 0; i < MEDIA_MAX; i++) {
			if (strcmp(typeAttr, MEDIAS_TO_FIND[i]) == 0) {
				t_media& tMedia = resultado.medias[typeAttr];
				const char* reg = it->attribute("region").value();

				// Calculamos la "calidad" de lo que acabamos de encontrar
				// 3 = Preferida (es), 2 = Europa (eu), 1 = Cualquier otra, 0 = Nada
				int puntuacionNueva = 1;
				if (strcmp(reg, peticion.regionPreferida.c_str()) == 0) puntuacionNueva = 3;
				else if (strcmp(reg, "eu") == 0) puntuacionNueva = 2;

				// Calculamos la "calidad" de lo que ya teniamos guardado
				int puntuacionActual = 0;
				if (!tMedia.url.empty()) {
					if (strcmp(tMedia.region.c_str(), peticion.regionPreferida.c_str()) == 0) puntuacionActual = 3;
					else if (tMedia.region == "eu") puntuacionActual = 2;
					else puntuacionActual = 1;
				}

				// Solo sobrescribimos si la nueva region es mejor que la actual
				if (puntuacionNueva > puntuacionActual) {
					tMedia.region = reg;
					tMedia.type = static_cast<MEDIA_TYPES>(i);
					tMedia.url = it->child_value();
					LOG_DEBUG("Mejor imagen encontrada: %s (%s)\n", MEDIAS_TO_FIND[i], reg);
				}
				break; 
			}
		}
	}

	// --- LOGS ---
	LOG_DEBUG("Juego: %s\n", resultado.nombre.c_str());
	if (resultado.medias.count("box-2D")) {
		LOG_DEBUG("URL Box (%d): %s\n",resultado.medias.count("box-2D"), resultado.medias["box-2D"].url.c_str());
	}
}

/**
*
*/
void Scrapper::procesarGamesDbConReintentos(std::string& urlBase, float &downloadProgress, ScraperAsk& peticion, ScraperResult& resultado) {
	int numWords = countWords(peticion.romnameUnscaped);
	std::string cutRomName = peticion.romnameUnscaped;
	std::string response;
	CurlClient downloader;
	std::string fullUrl;

	// --- INTENTO 1: Nombre completo limpio de simbolos ---
	if (!procesarRespuestaGamesDb(response, peticion, resultado)){
		LOG_DEBUG("No encontrado con nombre completo. Intentando quitar articulos...\n");
    
		// --- INTENTO 2: Quitar "Stop Words" (The, Of, And, etc.) ---
		// Solo lo hacemos si tiene mas de 2 palabras para no quedarnos con un string vacio
		if (numWords > 2) {
			cutRomName = quitarArticulos(peticion.romnameUnscaped);
		} else {
			cutRomName = removeLastWord(peticion.romnameUnscaped);
		}

		if (!cutRomName.empty() && cutRomName != peticion.romnameUnscaped) {
			fullUrl = urlBase + downloader.escape(cutRomName);
			response.clear();
			if (downloader.fetchUrl(fullUrl, response, &downloadProgress)) {
				procesarRespuestaGamesDb(response, peticion, resultado);
			}
		}

		// --- INTENTO 3: Recorte drastico (Si sigue sin aparecer) ---
		// Si despues de quitar articulos aun no tenemos gameid, probamos con las 2 primeras palabras
		if (peticion.gameid == -1) {
			LOG_DEBUG("Sigue sin aparecer. Recortando a las 2 primeras palabras...\n");
			cutRomName = getFirstWords(peticion.romnameUnscaped, 2);
        
			if (!cutRomName.empty()) {
				fullUrl = urlBase + downloader.escape(cutRomName);
				response.clear();
				if (downloader.fetchUrl(fullUrl, response, &downloadProgress)) {
					procesarRespuestaGamesDb(response, peticion, resultado);
				}
			}
		}
	}
}

/**
*
*/
bool Scrapper::procesarRespuestaGamesDb(std::string& jsonStr, ScraperAsk& peticion, ScraperResult& resultado) {
    picojson::value v;
    string err = picojson::parse(v, jsonStr);
    jsonStr.clear();
    if (!err.empty()) return false;

    const int regionPreferencia = obtenerRegionPreferenciaTGDB(peticion);
    
    // Variables para el seguimiento del mejor candidato
    int mejorPuntuacion = -1;
    int idSeleccionado = -1;
    string mejorOverview = "Sin descripcion.";

    picojson::object& root = v.get<picojson::object>();

	if (root.count("remaining_monthly_allowance") && (int)root["remaining_monthly_allowance"].get<double>() == 0) {
		InterlockedExchange(&CurlClient::g_abortScrapping, 1); // Avisar a todos para cerrar recursos
		g_status.abortType = ABORT_LIMIT_CUOTA;
		LOG_DEBUG("Limit of monthly querys achieved\n");
	}

    if (root.count("data") && root["data"].is<picojson::object>()) {
        picojson::object& dataObj = root["data"].get<picojson::object>();
        if (dataObj.count("games") && dataObj["games"].is<picojson::array>()) {
            picojson::array& games = dataObj["games"].get<picojson::array>();

            for (size_t i = 0; i < games.size(); ++i) {
                if (!games[i].is<picojson::object>()) continue;
                picojson::object& g = games[i].get<picojson::object>();

                int currentId = g.count("id") ? (int)g["id"].get<double>() : -1;
                string currentTitle = g.count("game_title") ? g["game_title"].get<string>() : "";
                string currentOverview = g.count("overview") ? g["overview"].get<string>() : "";
                int currentRegion = g.count("region_id") ? (int)g["region_id"].get<double>() : -1;

                // --- CALCULAR PUNTUACION ---
                int puntosActuales = 0;

                // 1. Prioridad: Coincidencia de palabras (Peso alto: 10 pts por palabra)
                puntosActuales += (countWordsContained(peticion.romnameUnscaped, currentTitle) * 10);

                // 2. Prioridad: Region (Peso bajo: Desempata si los titulos son iguales)
                if (currentRegion == regionPreferencia) {
                    puntosActuales += 5;
                } else if (currentRegion == 2) { // Europa
                    puntosActuales += 2;
                }

                // --- EVALUAR SI ES EL MEJOR ---
                if (puntosActuales > mejorPuntuacion) {
                    mejorPuntuacion = puntosActuales;
                    idSeleccionado = currentId;
                    mejorOverview = currentOverview.empty() ? "Sin descripcion." : currentOverview;
                }
            }

            if (idSeleccionado > -1) {
                LOG_DEBUG("ID Usado: %d (Score: %d)\n", idSeleccionado, mejorPuntuacion);
                resultado.sinopsis = mejorOverview;
                peticion.gameid = idSeleccionado;
                
                // Llamada para bajar las imagenes del ID ganador
                obtenerImagenesTGDB(peticion, resultado);
            }
        }
    }
    return idSeleccionado > -1;
}

/**
*
*/
void Scrapper::obtenerImagenesTGDB(ScraperAsk& peticion, ScraperResult& resultado) {
	CurlClient downloader;
	float downloadProgress = 0.0f;
	std::string response;

	std::string urlBase = "https://api.thegamesdb.net/v1/Games/Images";
	std::string fullUrl = urlBase + "?apikey=" + peticion.apiKeyTGDB;
	fullUrl += "&games_id=" + Constant::TipoToStr(peticion.gameid);
	LOG_DEBUG("Buscando imagenes en url: %s\n", fullUrl.c_str());

	if (downloader.fetchUrl(fullUrl, response, &downloadProgress)) {
		// Variables para almacenar las URLs finales
		string urlBoxart = "";
		string urlScreenshot = "";
		string urlTitlescreen = "";
		string urlFanart = "";

		picojson::value v;
		string err = picojson::parse(v, response); // jsonStr es el string que me has pasado
		response.clear();

		if (err.empty() && v.is<picojson::object>()) {
			picojson::object& root = v.get<picojson::object>();
    
			// 1. Validar que data y base_url existen
			if (root.count("data") && root["data"].is<picojson::object>()) {
				picojson::object& dataObj = root["data"].get<picojson::object>();
        
				// Obtener la URL base (usamos "medium" para no saturar la RAM de la 360)
				string baseUrl = "";
				if (dataObj.count("base_url") && dataObj["base_url"].is<picojson::object>()) {
					baseUrl = dataObj["base_url"].get<picojson::object>()["thumb"].get<string>();
				}

				// 2. Acceder al diccionario de imagenes
				if (dataObj.count("images") && dataObj["images"].is<picojson::object>()) {
					picojson::object& imagesDict = dataObj["images"].get<picojson::object>();
            
					// Convertimos el ID a buscar
					char idStr[16];
					sprintf(idStr, "%d", peticion.gameid); 

					if (imagesDict.count(idStr) && imagesDict[idStr].is<picojson::array>()) {
						picojson::array& imgList = imagesDict[idStr].get<picojson::array>();

						// 3. Iterar por la lista de imagenes para encontrar los tipos
						for (size_t i = 0; i < imgList.size(); ++i) {
							picojson::object& img = imgList[i].get<picojson::object>();
							string type = img["type"].get<string>();
                    
							// Boxart (buscamos solo el front)
							if (type == "boxart" && urlBoxart.empty()) {
								if (img["side"].get<string>() == "front") {
									urlBoxart = baseUrl + img["filename"].get<string>();
								}
							}
							// Screenshot (nos quedamos con el primero que aparezca)
							else if (type == "screenshot" && urlScreenshot.empty()) {
								urlScreenshot = baseUrl + img["filename"].get<string>();
							}
							// Titlescreen (titleshot en el codigo anterior, aqui es titlescreen)
							else if (type == "titlescreen" && urlTitlescreen.empty()) {
								urlTitlescreen = baseUrl + img["filename"].get<string>();
							}
							else if (type == "fanart" && urlFanart.empty()) {
								urlFanart = baseUrl + img["filename"].get<string>();
							}
						}
					}
				}
			}
		}

		// Imprimir resultados para verificar
		LOG_DEBUG("Boxart: %s\n", urlBoxart.c_str());
		LOG_DEBUG("Screenshot: %s\n", urlScreenshot.c_str());
		LOG_DEBUG("Fanart: %s\n", urlFanart.c_str());
		LOG_DEBUG("Titlescreen: %s\n", urlTitlescreen.c_str());

		if (!urlTitlescreen.empty())
			resultado.medias.insert(
				std::pair<std::string, t_media>(
					MEDIAS_TO_FIND[MEDIA_TITLE], 
					t_media(MEDIA_TITLE, peticion.regionPreferida, urlTitlescreen)
				)
			);

		if (!urlScreenshot.empty())
			resultado.medias.insert(
				std::pair<std::string, t_media>(
					MEDIAS_TO_FIND[MEDIA_SS], 
					t_media(MEDIA_SS, peticion.regionPreferida, urlScreenshot)
				)
			);
		else if (!urlFanart.empty())
			resultado.medias.insert(
				std::pair<std::string, t_media>(
					MEDIAS_TO_FIND[MEDIA_SS], 
					t_media(MEDIA_SS, peticion.regionPreferida, urlFanart)
				)
			);

		if (!urlBoxart.empty())
			resultado.medias.insert(
				std::pair<std::string, t_media>(
					MEDIAS_TO_FIND[MEDIA_BOX], 
					t_media(MEDIA_BOX, peticion.regionPreferida, urlBoxart)
				)
			);
	}
}

std::string Scrapper::getRelativeDir(std::string s){
	if (s.empty())
		return "";
	//Buscamos el último separador de carpeta para aislar el nombre
	std::size_t lastSep = s.find_last_of("/\\");
	if (lastSep != std::string::npos){
		//Pero realmente queremos incluir el ultimo directorio
		lastSep = s.substr(0, lastSep).find_last_of("/\\");
	}
	std::size_t startSearch = (lastSep == string::npos) ? 0 : lastSep + 1;
	return s.substr(startSearch);
}

/**
*
*/
void Scrapper::guardarRecursos(SafeDownloadQueue& dwQueue, ScraperResult &resultado, bool overwrite){
	// 1. Guardar Sinopsis
	dirutil dir;
	std::string rutaTxt = resultado.sinopsisdir + Constant::getFileSep() + resultado.filenameNoExt + ".txt";
	
	if (resultado.saveToBin){
		std::string relativeDir = getRelativeDir(rutaTxt);
		if (overwrite && !resultado.sinopsis.empty()) filePackage.RemoveFile(relativeDir);
		std::string text = filePackage.GetFileText(relativeDir);
		if (text.empty() && !resultado.sinopsis.empty()){
			LOG_DEBUG("Storing text to bin with relative dir: %s\n", relativeDir.c_str());
			filePackage.AddFileToDisk(relativeDir, NULL, 0, resultado.sinopsis);
		}
	} else {
		if (overwrite && !resultado.sinopsis.empty()) dir.borrarArchivo(rutaTxt);
		if (!dir.fileExists(rutaTxt.c_str()) && !resultado.sinopsis.empty()) {
			guardarArchivoTexto(rutaTxt, resultado.sinopsis);
		}
	}
	

	// 2. Guardar Imagenes
	std::map<std::string, t_media>::iterator it;
	for (it = resultado.medias.begin(); it != resultado.medias.end(); ++it) {
		std::string destDir = "";
		switch (it->second.type) {
			case MEDIA_TITLE: destDir = resultado.titledir; break;
			case MEDIA_SS:    destDir = resultado.snapdir; break;
			case MEDIA_BOX:   destDir = resultado.boxdir; break;
			default: continue;
		}
		std::string rutaImg = destDir + Constant::getFileSep() + resultado.filenameNoExt + ".png";
		if (overwrite){
			if (resultado.saveToBin) filePackage.RemoveFile(getRelativeDir(rutaImg));
			else dir.borrarArchivo(rutaImg);
		}
		if (!dir.fileExists(rutaImg.c_str()) && !it->second.url.empty()) {
			DownloadTask task;
			task.url = it->second.url;
			task.destPath = rutaImg;
			task.downloadProgress = 0.0f;
			task.saveToBin = resultado.saveToBin;
			LOG_DEBUG("Descargando imagen: %s con url: %s\n", dir.getFileName(rutaImg).c_str(), task.url.c_str());
			dwQueue.push(task); // Encolamos para el otro hilo
			LOG_DEBUG("Imagen encolada\n");
		}
	}
}



/* Borra los datos de scrapeo de un sistema o de un solo juego. */
int Scrapper::deleteScrappedData(ConfigEmu& emulatorCfg, const std::string& onlyGame){
	dirutil dir;
	std::string assetsdir = dir.getPathPrefix(emulatorCfg.assets);
	if (assetsdir.empty()) return 0;

	const char sep = Constant::tempFileSep[0];
	if (assetsdir[assetsdir.size() - 1] != sep && assetsdir[assetsdir.size() - 1] != '/' && assetsdir[assetsdir.size() - 1] != '\\'){
		assetsdir += sep;
	}

	const bool saveToBin = CfgLoader::configMain[cfg::packedImages].valueBool;
	int removed = 0;

	if (saveToBin){
		std::string packetAssetsFile = dir.getPathPrefix(emulatorCfg.assets + Constant::getFileSep() + SCRAPPING_DAT);
		FilePackage package;
		if (package.Load(packetAssetsFile)){
			const int before = package.GetFileCount();
			if (onlyGame.empty()){
				std::vector<std::string> prefixes;
				for (int i = 0; i < ASSETS_MAX; i++){
					prefixes.push_back(std::string(ASSETS_DIR[i]) + Constant::getFileSep());
				}
				package.RemoveFilesByPrefixes(prefixes);
			} else {
				std::vector<std::string> names;
				for (int i = 0; i < ASSETS_MAX; i++){
					const std::string sub = std::string(ASSETS_DIR[i]) + Constant::getFileSep();
					names.push_back(sub + onlyGame + ".png");
					names.push_back(sub + onlyGame + ".txt");
				}
				package.RemoveFiles(names);
			}
			removed += before - package.GetFileCount();
		}
	}

	// Ficheros sueltos (cuando packedImages=no, o restos de una etapa anterior).
	for (int i = 0; i < ASSETS_MAX; i++){
		const std::string subPath = assetsdir + ASSETS_DIR[i];
		if (onlyGame.empty()){
			if (dir.dirExists(subPath.c_str())){
				dir.borrarDir(subPath);
				removed++;
			}
		} else {
			const char* exts[2] = {".png", ".txt"};
			for (int e = 0; e < 2; e++){
				const std::string f = subPath + Constant::getFileSep() + onlyGame + exts[e];
				if (dir.fileExists(f.c_str())){
					dir.borrarArchivo(f);
					removed++;
				}
			}
		}
	}

	LOG_INFO("Scraper: borrados %d elementos de '%s'%s%s\n", removed, emulatorCfg.name.c_str(),
		onlyGame.empty() ? "" : " / ", onlyGame.c_str());
	return removed;
}

void Scrapper::ShutdownScrapper() {
	InterlockedExchange(&CurlClient::g_abortScrapping, 1); // Avisar a todos para cerrar recursos
	if (hMainThread != NULL) {
		// Esperar hasta 5 segundos a que los hilos cierren sockets y archivos
		WaitForSingleObject(hMainThread, 5000);
		CloseHandle(hMainThread);
		hMainThread = NULL;
	}
}

int Scrapper::obtenerRegionPreferenciaTGDB(ScraperAsk& peticion){
	if (peticion.regionPreferida == "es"){
		return REG_SPAIN;
	} else if (peticion.regionPreferida == "jp"){
		return REG_JAPAN;
	} else if (peticion.regionPreferida == "eu"){
		return REG_EUROPE;
	} else if (peticion.regionPreferida == "us"){
		return REG_USA;
	} else {
		return REG_WORLDWIDE;
	}
}

void Scrapper::actualizarProgreso(const char* emu, const char* juego) {
	EnterCriticalSection(&g_status.cs);
	g_status.procesados++;
	strncpy(g_status.emuActual, emu, 63);
	g_status.emuActual[63] = '\0';
	strncpy(g_status.juegoActual, juego, 127);
	g_status.juegoActual[127] = '\0';
	LeaveCriticalSection(&g_status.cs);
}

std::string Scrapper::leerArchivoTexto(const std::string& ruta) {
	// 1. Abrimos el flujo de entrada
	std::ifstream archivo(ruta.c_str(), std::ios::in | std::ios::binary);
    
	if (!archivo.is_open()) {
		return ""; // O manejar el error segun necesites
	}

	// 2. Buscamos el final del archivo para saber su tamanyo
	archivo.seekg(0, std::ios::end);
	std::size_t tamano = (std::size_t)archivo.tellg();
    
	// 3. Preparamos el string con el tamanyo exacto (evita reasignaciones)
	std::string contenido;
	contenido.reserve(tamano);
    
	// 4. Volvemos al principio y leemos
	archivo.seekg(0, std::ios::beg);
	contenido.assign((std::istreambuf_iterator<char>(archivo)),
						std::istreambuf_iterator<char>());

	archivo.close();
	return contenido;
}	

bool Scrapper::guardarArchivoTexto(const std::string& ruta, const std::string& contenido) {
	// Abrimos el flujo de salida en modo binario
	std::ofstream archivo(ruta.c_str(), std::ios::out | std::ios::binary);

	if (!archivo.is_open()) {
		// En Xbox 360, esto suele fallar si la ruta no existe o el dispositivo no esta montado
		return false; 
	}

	// Escribimos todo el bloque de memoria del string de golpe
	archivo.write(contenido.data(), contenido.size());

	archivo.close();

	// Verificamos si hubo algun error durante la escritura (ej: disco lleno)
	return !archivo.fail();
}

// Una version ultra-simple para limpiar caracteres UTF-8 comunes en nombres de juegos
std::string Scrapper::cleanUTF8(const std::string& str) {
	std::string out;
	for (std::size_t i = 0; i < str.length(); ++i) {
		unsigned char c = (unsigned char)str[i];
		if (c < 0x80) out += str[i]; // ASCII estandar
		else if (c == 0xC3) { // Caracteres extendidos comunes (acentos)
			i++;
			if (i < str.length()) {
				unsigned char c2 = (unsigned char)str[i];
				if (c2 == 0xA1) out += 'a'; 
				else if (c2 == 0xA9) out += 'e'; 
				else if (c2 == 0xAD) out += 'i'; 
				else if (c2 == 0xB3) out += 'o'; 
				else if (c2 == 0xBA) out += 'u'; 
				else if (c2 == 0xB1) out += 'n'; 
			}
		}
	}
	return out;
}

/**
*
*/
bool Scrapper::cargarEquivalencias(const std::string& nombreArchivo) {
    std::ifstream file(nombreArchivo.c_str());
    std::string line;
    bool seccionEncontrada = false;

    if (!file.is_open()) return false;

    while (std::getline(file, line)) {
        // Eliminar espacios en blanco al inicio/final si fuera necesario (opcional)
            
        // 1. Buscamos el inicio de la seccion
        if (line == "[SCREENSCRAPPER_TO_GAMESDB]") {
            seccionEncontrada = true;
            continue; // Pasamos a la siguiente linea
        }

        // 2. Si ya estamos en la seccion correcta, procesamos los datos
        if (seccionEncontrada) {
            // Si encontramos otra seccion (empieza por [), dejamos de leer
            if (!line.empty() && line[0] == '[') {
                break; 
            }

            // Ignorar comentarios o lineas vacias
            if (line.empty() || line[0] == '#') {
                continue;
            }

            // 3. Extraer clave=valor
            size_t pos = line.find('=');
            if (pos != std::string::npos) {
                std::string keyStr = line.substr(0, pos);
                std::string valueStr = line.substr(pos + 1);

                int key = atoi(keyStr.c_str());
                int value = atoi(valueStr.c_str());

                gsTogdGameid[key] = value;
            }
        }
    }
    file.close();
    return seccionEncontrada;
}

std::string Scrapper::quitarArticulos(std::string texto) {
    // Lista de "Stop Words" en ingles y espanyol
    const char* stopWords[] = { "the", "a", "an", "of", "and", "for", "with", "in", "on", "at", "to", "el", "la", "los", "las", "de", "y" };
    const int numStopWords = sizeof(stopWords) / sizeof(stopWords[0]);

    std::stringstream ss(texto);
    std::string palabra, resultado = "";
    bool primero = true;

    while (ss >> palabra) {
        std::string palabraLower = toLower(palabra);
        bool esStopWord = false;

        for (int i = 0; i < numStopWords; ++i) {
            if (palabraLower == stopWords[i]) {
                esStopWord = true;
                break;
            }
        }

        if (!esStopWord) {
            if (!primero) resultado += " ";
            resultado += palabra;
            primero = false;
        }
    }
    return resultado;
}

std::string Scrapper::getFirstWords(std::string text, int n) {
    if (n <= 0) return "";
    
    std::stringstream ss(text);
    std::string palabra;
    std::string resultado = "";
    int contador = 0;

    // Extraemos palabras una a una hasta llegar al limite 'n'
    while (ss >> palabra && contador < n) {
        if (contador > 0) {
            resultado += " "; // Anyadimos espacio entre palabras
        }
        resultado += palabra;
        contador++;
    }

    return resultado;
}

std::string Scrapper::removeLastWord(std::string text) {
    // 1. Eliminamos espacios en blanco al final (trim right) 
    // para asegurar que el ultimo caracter no sea un espacio.
    size_t last = text.find_last_not_of(" \t\n\r");
    if (last == std::string::npos) return ""; // El string solo tiene espacios
    
    std::string str = text.substr(0, last + 1);

    // 2. Buscamos el ultimo espacio que separa la ultima palabra
    size_t pos = str.find_last_of(" \t\n\r");

    // 3. Si no hay espacios, significa que solo hay una palabra
    if (pos == std::string::npos) {
        return ""; 
    }

    // 4. Devolvemos el string hasta la posicion del espacio
    return str.substr(0, pos);
}

int Scrapper::countWords(std::string text) {
    int count = 0;
    bool inWord = false;

    for (size_t i = 0; i < text.length(); ++i) {
        // Consideramos espacio, tabulador o saltos de linea como separadores
        if (isspace(text[i])) {
            inWord = false;
        } 
        else if (!inWord) {
            // Si no estabamos en una palabra y encontramos un caracter, empieza una nueva
            inWord = true;
            count++;
        }
    }
    return count;
}

// Funcion auxiliar para convertir a minusculas (VS2010 compatible)
std::string Scrapper::toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), ::tolower);
    return s;
}

int Scrapper::countWordsContained(std::string text1, std::string text2) {
    if (text1.empty() || text2.empty()) return 0;

    // Convertimos ambos a minusculas para una comparacion justa
    std::string s1 = toLower(text1);
    std::string s2 = toLower(text2);

    std::stringstream ss(s1);
    std::string palabra;
    int coincidencias = 0;

    while (ss >> palabra) {
        // Buscamos la palabra de text1 dentro de text2
        if (s2.find(palabra) != std::string::npos) {
            coincidencias++;
        }
    }

    return coincidencias;
}

/*void testCurl(){
	CurlClient downloader;
	std::string response;
	float downloadProgress = 0.0f;

	ScraperAsk peticion;
	peticion.regionPreferida = "eu";
	peticion.lenguaPreferida = "es";
	peticion.sistema = 2;
	// El nombre de la ROM suele tener espacios o caracteres especiales
	peticion.romname = downloader.escape("alex kidd in miracle world");
		
	//std::string urlInfo = "https://api.screenscraper.fr/api2/jeuInfos.php";
	std::string urlInfo = "https://141.94.139.59/api2/jeuInfos.php";
	urlInfo += "?devid=jelos&devpassword=jelos&softname=scrapdos1&output=xml&ssid=test&sspassword=test";
	urlInfo += "&systemeid=" + Constant::TipoToStr(peticion.sistema);
	urlInfo	+= "&romtype=rom&romnom=" + peticion.romname;

	printf("Iniciando descarga...\n");

	//if (downloader.fetchUrl(urlInfo, response, &downloadProgress)) {
	response = leerArchivoTexto("D:\\develop\\Github\\xbox360\\project\\Salvia\\test\\screenscrapper.xml");
		LOG_DEBUG("\rProgreso: 100%% | Descarga completada. Tamanyo: %d bytes\n", response.size());
		ScraperResult resultado;
		procesarRespuestaScreenscraper(response, peticion, resultado);
		LOG_DEBUG("Informacion descargada");
	//} else {
	//    printf("\nError en la descarga.\n");
	//}
}*/

// Replace | in field values so pipe-delimited parsing doesn't break
static void escape_pipe(std::string& s) {
	for (std::size_t i = 0; i < s.size(); i++)
		if (s[i] == '|') s[i] = '-';
}

std::string Scrapper::scrapQuakeList(){
	CurlClient downloader;
	std::string response;
	float downloadProgress = 0.0f;

	if (!downloader.fetchUrl(QUAKE_LIST_URL, response, &downloadProgress)) {
		LOG_DEBUG("scrapQuakeList: download failed");
		return "";
	}

	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_string(response.c_str());
	response.clear();

	if (!result) {
		LOG_DEBUG("scrapQuakeList: pugixml parse error: %s", result.description());
		return "";
	}

	// Navigate to <table class="servers">
	pugi::xml_node html = doc.document_element();
	if (!html) return "";
	pugi::xml_node body = html.child("body");
	if (!body) return "";
	pugi::xml_node frame = body.find_child_by_attribute("div", "id", "frame");
	if (!frame) return "";
	pugi::xml_node main_div = frame.find_child_by_attribute("div", "id", "main");
	if (!main_div) return "";
	pugi::xml_node middle = main_div.find_child_by_attribute("div", "id", "middle");
	if (!middle) return "";
	pugi::xml_node middletext = middle.find_child_by_attribute("div", "id", "middletext");
	if (!middletext) return "";
	pugi::xml_node table = middletext.find_child_by_attribute("table", "class", "servers");
	if (!table) {
		LOG_DEBUG("scrapQuakeList: table.servers not found");
		return "";
	}

	std::string result_data;
	char players_buf[32];
	int row_idx = 0;

	// Iterate <tr> rows, skipping the header row (row 1)
	for (pugi::xml_node tr = table.child("tr"); tr; tr = tr.next_sibling("tr")) {
		row_idx++;
		if (row_idx == 1) continue;

		// Get <td> cells in order
		pugi::xml_node td = tr.child("td");
		if (!td) continue;
		// td[0] = location, skip
		td = td.next_sibling("td");
		if (!td) continue;
		pugi::xml_node td_desc = td;       // td[1] = description (server name)
		td = td.next_sibling("td");
		if (!td) continue;
		pugi::xml_node td_addr = td;       // td[2] = address
		td = td.next_sibling("td");
		if (!td) continue;
		pugi::xml_node td_map = td;        // td[3] = map
		td = td.next_sibling("td");
		if (!td) continue;
		// td[4] = misc, skip
		td = td.next_sibling("td");
		if (!td) continue;
		pugi::xml_node td_players = td;    // td[5] = players (format "x/y")
		td = td.next_sibling("td");
		if (!td) continue;
		pugi::xml_node td_type = td;       // td[6] = type (gametype)

		// Extract server name from <a> inside description cell
		std::string name = Constant::Trim(td_desc.child("a").child_value());

		// Extract address (text content of the cell, e.g. "10.0.0.1:27500")
		std::string address = Constant::Trim(td_addr.child_value());

		// Extract map name from <a> inside map cell
		std::string map = Constant::Trim(td_map.child("a").child_value());

		// Extract game type from <a> inside type cell
		std::string gametype = Constant::Trim(td_type.child("a").child_value());

		// Extract player count (format "x/y")
		std::string players_str = Constant::Trim(td_players.child_value());
		int players = 0, max_players = 0;
		sscanf(players_str.c_str(), "%d/%d", &players, &max_players);

		// Skip malformed entries
		if (name.empty() || address.empty())
			continue;

		// Escape pipe characters in fields
		escape_pipe(name);
		escape_pipe(map);
		escape_pipe(gametype);

		// Format: name|map|address|gametype|players|max_players
		sprintf(players_buf, "%d|%d", players, max_players);
		result_data += name + "|" + map + "|" + address + "|" + gametype + "|" + players_buf + "\n";
	}

	LOG_DEBUG("scrapQuakeList: parsed %d servers", row_idx - 1);
	return result_data;
}