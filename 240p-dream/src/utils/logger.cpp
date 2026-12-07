#pragma once
#include "logger.h"
#include <io/fileio.h>

#ifdef _XBOX
    #include <xtl.h>
#else
    #include <windows.h>
#endif
#include <time.h>
#include <sys/stat.h>
#include <cstdio>


unsigned int Logger::numLogs = 0;
char Logger::messageBuffer[MAX_MSG_BUFFER_LEN]; 
const char* Logger::ERRLEVELSTXT[L_MAX] = { "DEBUG", "INFO", "WARN", "ERROR", "LIBRETRO" };
int Logger::errorLevel = L_DEBUG;

static CRITICAL_SECTION logSync;
static bool csInitialized = false;
static std::string s_logPath;

Logger::Logger(const char* filename) {
    if (!csInitialized) {
        InitializeCriticalSection(&logSync);
        csInitialized = true;
    }
	size_t len = strlen(filename);
	logFilepath = new char[len + 1]	;
	strcpy_s(logFilepath, len + 1, filename);

	/* El log de errores sobrevive a la sesion. Si crece demasiado, se rota a
	 * salvia.log.old para no llenar el disco de la consola. */
	s_logPath = filename;
	struct stat st;
	if (stat(filename, &st) == 0 && st.st_size > (2 * 1024 * 1024)){
		const std::string oldPath = s_logPath + ".old";
		remove(oldPath.c_str());
		rename(filename, oldPath.c_str());
	}
}

void Logger::write(int level, const char* fmt, ...) {
	if (!fmt || level < 0 || level >= L_MAX) return;

#ifdef DEBUG_LOG
	const int minLevel = Logger::errorLevel;
#else
	/* Release: el fichero guarda INFO/WARN/ERROR; DEBUG se queda fuera salvo
	 * que el build se compile con DEBUG_LOG. Asi siempre hay contexto cuando
	 * algo falla, sin escribir en cada frame. */
	const int minLevel = (Logger::errorLevel > L_INFO) ? Logger::errorLevel : L_INFO;
#endif
	if (level < minLevel) return;

	EnterCriticalSection(&logSync);

	char levelStr[25];
	SYSTEMTIME st;
	char timestamp[32];
	GetLocalTime(&st);
	_snprintf(timestamp, sizeof(timestamp), "%04d-%02d-%02d %02d:%02d:%02d", 
			  st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

	va_list args;
	va_start(args, fmt);
	int n = _vsnprintf_s(messageBuffer, MAX_MSG_BUFFER_LEN, _TRUNCATE, fmt, args);
	va_end(args);

	if (n < 0 || n >= MAX_MSG_BUFFER_LEN - 1) {
		messageBuffer[MAX_MSG_BUFFER_LEN - 1] = '\0';
	}

	char finalBuffer[MAX_MSG_BUFFER_LEN];

	// Usamos sizeof(finalBuffer) - 2 para dejar sitio al \n y al \0
	int res = _snprintf(finalBuffer, sizeof(finalBuffer) - 1, "%s", messageBuffer);

	// Si hubo truncado o error, aseguramos el cierre y el salto de linea al final
	if (res < 0 || res >= (int)sizeof(finalBuffer) - 1) {
		finalBuffer[sizeof(finalBuffer) - 1] = '\0';
	}

	strcpy(levelStr, " [");
	strcat(levelStr, ERRLEVELSTXT[level]);
	strcat(levelStr, "] ");

	/* Volcado a fichero: timestamp + nivel + mensaje. Se abre en append y se
	 * cierra en cada linea para que el log quede completo aunque la consola se
	 * apague de golpe. */
	if (!s_logPath.empty()){
		std::ofstream logFile(s_logPath.c_str(), std::ios::out | std::ios::app | std::ios::binary);
		if (logFile.is_open()){
			logFile << timestamp << levelStr << finalBuffer;
			const std::size_t msgLen = strlen(finalBuffer);
			if (msgLen == 0 || finalBuffer[msgLen - 1] != '\n'){
				logFile << "\n";
			}
			logFile.flush();
		}
	}

#ifdef _XBOX
	/* En la Xbox 360 OutputDebugStringA acaba en la salida de depuracion del kernel,
	 * que VUELVE a interpretar el texto como formato de printf.  Un '%' que venga en
	 * los datos (una URL con "%20System" lleva un "%20S": cadena ancha) lee un
	 * argumento que no existe: excepcion en el kernel y reinicio de la consola
	 * (descarga de cheats de Master System, excepcion en 0x8010DF28).  Se duplica
	 * cada '%' para que salga tal cual.  Va aqui y no en cada llamada porque
	 * cualquier LOG_* con una URL, un nombre de ROM o texto de la red puede traerlo. */
	char safeBuffer[MAX_MSG_BUFFER_LEN * 2];
	{
		int j = 0;
		for (int i = 0; finalBuffer[i] != '\0' && j < (int)sizeof(safeBuffer) - 2; i++){
			if (finalBuffer[i] == '%')
				safeBuffer[j++] = '%';
			safeBuffer[j++] = finalBuffer[i];
		}
		safeBuffer[j] = '\0';
	}
	const char* salida = safeBuffer;
#else
	const char* salida = finalBuffer;
#endif

	OutputDebugStringA(timestamp);
	OutputDebugStringA(levelStr);
	OutputDebugStringA(salida);

	char* ptr = strchr(finalBuffer, '\n');
	if (ptr == nullptr) {
		OutputDebugStringA("\n");
	}

	LeaveCriticalSection(&logSync);
}