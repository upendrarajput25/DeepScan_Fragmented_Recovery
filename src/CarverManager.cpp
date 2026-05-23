#include "CarverManager.h"
#include "GenericCarver.h"
#include "JpegCarver.h"
#include "PngCarver.h"
#include "GifCarver.h"
#include "PdfCarver.h"

CarverManager::CarverManager() {
    registerDefaultCarvers();
}

void CarverManager::registerDefaultCarvers() {
    // 1. Specialized JPEG Carver
    m_carvers.push_back(std::make_unique<JpegCarver>());
    
    // 2. Specialized PNG Carver
    m_carvers.push_back(std::make_unique<PngCarver>());
    
    // 3. Specialized GIF Carver
    m_carvers.push_back(std::make_unique<GifCarver>());
    
    // 4. Specialized PDF Carver
    m_carvers.push_back(std::make_unique<PdfCarver>());
    
    // 5. ZIP / DOCX / XLSX / PPTX (Header: PK\x03\x04, No reliable fixed footer, often ends with central directory record)
    m_carvers.push_back(std::make_unique<GenericCarver>("zip", std::vector<uint8_t>{0x50, 0x4B, 0x03, 0x04}, std::vector<uint8_t>{0x50, 0x4B, 0x05, 0x06}, 1024*1024*100)); // 100MB max
    
    // 6. RAR (Header: Rar!\x1A\x07)
    m_carvers.push_back(std::make_unique<GenericCarver>("rar", std::vector<uint8_t>{0x52, 0x61, 0x72, 0x21, 0x1A, 0x07}));
    
    // 7. 7Z (Header: 37 7A BC AF 27 1C)
    m_carvers.push_back(std::make_unique<GenericCarver>("7z", std::vector<uint8_t>{0x37, 0x7A, 0xBC, 0xAF, 0x27, 0x1C}));
    
    // 8. DOC/XLS/PPT OLE (Header: D0 CF 11 E0 A1 B1 1A E1)
    m_carvers.push_back(std::make_unique<GenericCarver>("doc", std::vector<uint8_t>{0xD0, 0xCF, 0x11, 0xE0, 0xA1, 0xB1, 0x1A, 0xE1}));
    
    // 9. MP4 (Header: ....ftyp)
    // Match 'ftyp' at offset 4. We will just use a heuristic generic carver for now and set a max size of 500MB
    m_carvers.push_back(std::make_unique<GenericCarver>("mp4", std::vector<uint8_t>{'f', 't', 'y', 'p'}, std::vector<uint8_t>{}, 1024*1024*500, 4));
    
    // 10. MP3 (Header: ID3 or FF FB)
    m_carvers.push_back(std::make_unique<GenericCarver>("mp3", std::vector<uint8_t>{'I', 'D', '3'}));
    
    // 11. WAV (Header: RIFF....WAVE)
    m_carvers.push_back(std::make_unique<GenericCarver>("wav", std::vector<uint8_t>{'R', 'I', 'F', 'F'}, std::vector<uint8_t>{}, 1024*1024*100, 0, std::vector<uint8_t>{'W', 'A', 'V', 'E'}, 8));
    
    // 12. AVI (Header: RIFF....AVI )
    m_carvers.push_back(std::make_unique<GenericCarver>("avi", std::vector<uint8_t>{'R', 'I', 'F', 'F'}, std::vector<uint8_t>{}, 1024*1024*500, 0, std::vector<uint8_t>{'A', 'V', 'I', ' '}, 8));
    
    // 13. BMP (Header: BM)
    m_carvers.push_back(std::make_unique<GenericCarver>("bmp", std::vector<uint8_t>{'B', 'M'}, std::vector<uint8_t>{}, 1024*1024*50));
    
    // 14. EXE/DLL (PE) (Header: MZ)
    m_carvers.push_back(std::make_unique<GenericCarver>("exe", std::vector<uint8_t>{'M', 'Z'}));
    
    // 15. ELF (Header: 7F 45 4C 46)
    m_carvers.push_back(std::make_unique<GenericCarver>("elf", std::vector<uint8_t>{0x7F, 'E', 'L', 'F'}));
    
    // 16. RTF (Header: {\rtf1)
    m_carvers.push_back(std::make_unique<GenericCarver>("rtf", std::vector<uint8_t>{'{', '\\', 'r', 't', 'f', '1'}));
    
    // 17. HTML (Header: <html)
    m_carvers.push_back(std::make_unique<GenericCarver>("html", std::vector<uint8_t>{'<', 'h', 't', 'm', 'l'}, std::vector<uint8_t>{'<', '/', 'h', 't', 'm', 'l', '>'}, 1024*1024*10));
    
    // 18. XML (Header: <?xml)
    m_carvers.push_back(std::make_unique<GenericCarver>("xml", std::vector<uint8_t>{'<', '?', 'x', 'm', 'l'}, std::vector<uint8_t>{'>'}, 1024*1024*10)); // simple footer
    
    // 19. GZ (Header: 1F 8B)
    m_carvers.push_back(std::make_unique<GenericCarver>("gz", std::vector<uint8_t>{0x1F, 0x8B}));
    
    // 20. BZIP2 (Header: BZh)
    m_carvers.push_back(std::make_unique<GenericCarver>("bz2", std::vector<uint8_t>{'B', 'Z', 'h'}));
}

std::vector<ICarver*> CarverManager::findMatches(const uint8_t* buffer, size_t size) const {
    std::vector<ICarver*> matches;
    for (const auto& carver : m_carvers) {
        if (carver->checkSignature(buffer, size)) {
            matches.push_back(carver.get());
        }
    }
    return matches;
}
