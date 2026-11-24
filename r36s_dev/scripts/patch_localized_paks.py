"""main.pak GOTY en otros idiomas (1.2.0.1093 ES/DE/FR/IT). Va despues de patch_utf8fonts.py.
- Fuentes (data/*.txt) en UTF-8 con BOM y properties/LawnStrings.txt en UTF-16LE con BOM.
  El motor usa 1 byte por caracter (Windows-1252): Sexy::TextFileToCp1252() convierte segun el BOM
  (sin BOM no toca nada: los paks en ingles quedan igual). La usan DescParser y TodStringFile.
- ImageFont: los pares de kerning se leian como UTF-8 (std::range_error con letras de 1252).
- WStringToString usaba wcstombs con el locale "C" (falla con letras no ASCII): ahora es la inversa
  exacta de StringToWString (cada wchar <= 0xFF -> 1 byte).
Uso: python patch_localized_paks.py [raiz del proyecto]"""
import sys, os
ROOT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')

def patch(rel, pairs):
    p = os.path.join(ROOT, rel)
    s = open(p, encoding='utf-8').read()
    for old, new in pairs:
        if new in s:
            continue
        assert s.count(old) == 1, (rel, old[:70])
        s = s.replace(old, new)
    open(p, 'w', encoding='utf-8', newline='').write(s)
    print('ok', rel)

# 1) Common.h / Common.cpp: conversor compartido + WStringToString sin locale
patch('SexyAppFramework/Common.h', [(
    'std::wstring		StringToWString(const std::string &theString);\n',
    'std::wstring		StringToWString(const std::string &theString);\n'
    'std::string		TextFileToCp1252(const std::string& theData); // R36S: UTF-8/UTF-16 con BOM -> Windows-1252\n')])

patch('SexyAppFramework/Common.cpp', [(
'''std::string Sexy::WStringToString(const std::wstring &theString)
{
	size_t aRequiredLength = wcstombs( NULL, theString.c_str(), 0 );
	if (aRequiredLength < 16384)
	{
		char aBuffer[16384];
		wcstombs( aBuffer, theString.c_str(), 16384 );
		return std::string(aBuffer);
	}
	else
	{
		DBG_ASSERTE(aRequiredLength != (size_t)-1);
		if (aRequiredLength == (size_t)-1) return "";

		char* aBuffer = new char[aRequiredLength+1];
		wcstombs( aBuffer, theString.c_str(), aRequiredLength+1 );
		std::string aStr = aBuffer;
		delete[] aBuffer;
		return aStr;
	}
}''',
'''// R36S: inversa exacta de StringToWString (los textos del motor son Windows-1252, 1 byte por caracter).
// Antes usaba wcstombs con el locale "C", que falla con cualquier letra no ASCII (paks en otros idiomas).
std::string Sexy::WStringToString(const std::wstring &theString)
{
	std::string aString;
	aString.reserve(theString.length());
	for (size_t i = 0; i < theString.length(); ++i)
		aString += theString[i] <= 0xFF ? (char)theString[i] : '?';
	return aString;
}

// R36S: archivos de texto de los paks GOTY en otros idiomas -> Windows-1252.
// UTF-8 con BOM (fuentes) y UTF-16LE con BOM (LawnStrings.txt). Sin BOM se devuelve igual.
static char CodePointToCp1252(unsigned int cp)
{
	static const unsigned short k1252[32] = { // 0x80-0x9F
		0x20AC,0,0x201A,0x0192,0x201E,0x2026,0x2020,0x2021,0x02C6,0x2030,0x0160,0x2039,0x0152,0,0x017D,0,
		0,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,0x02DC,0x2122,0x0161,0x203A,0x0153,0,0x017E,0x0178 };
	if (cp < 0x80 || (cp >= 0xA0 && cp < 0x100))
		return (char)cp;
	for (int k = 0; k < 32; k++)
		if (k1252[k] == cp)
			return (char)(0x80 + k);
	return '?';
}

std::string Sexy::TextFileToCp1252(const std::string& theData)
{
	const unsigned char* d = (const unsigned char*)theData.data();
	size_t n = theData.size();
	std::string aOut;
	if (n >= 2 && d[0] == 0xFF && d[1] == 0xFE) // UTF-16LE
	{
		aOut.reserve(n / 2);
		for (size_t i = 2; i + 1 < n; i += 2)
		{
			unsigned int cp = d[i] | (d[i + 1] << 8);
			if (cp >= 0xD800 && cp <= 0xDFFF) { if (cp < 0xDC00) i += 2; aOut += '?'; continue; } // par sustituto: fuera de 1252
			aOut += CodePointToCp1252(cp);
		}
		return aOut;
	}
	if (n >= 3 && d[0] == 0xEF && d[1] == 0xBB && d[2] == 0xBF) // UTF-8
	{
		aOut.reserve(n);
		size_t i = 3;
		while (i < n)
		{
			unsigned char c = d[i];
			unsigned int cp; int extra;
			if (c < 0x80) { aOut += (char)c; i++; continue; }
			else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; extra = 1; }
			else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; extra = 2; }
			else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; extra = 3; }
			else { aOut += (char)c; i++; continue; } // byte suelto: dejarlo como esta
			if (i + extra >= n) { aOut += '?'; break; } // secuencia cortada al final
			bool ok = true;
			for (int k = 1; k <= extra; k++)
			{
				if ((d[i + k] & 0xC0) != 0x80) { ok = false; break; }
				cp = (cp << 6) | (d[i + k] & 0x3F);
			}
			if (!ok) { aOut += (char)c; i++; continue; }
			i += extra + 1;
			aOut += CodePointToCp1252(cp);
		}
		return aOut;
	}
	return theData;
}''')])

# 2) DescParser: usar el conversor compartido (reemplaza el de patch_utf8fonts.py)
p = os.path.join(ROOT, 'SexyAppFramework/misc/DescParser.cpp')
s = open(p, encoding='utf-8').read()
if 'static std::string Utf8ToCp1252' in s:
    a = s.index('\n// UTF-8 -> Windows-1252 (1 byte por caracter')
    b = s.index('\n}\n', s.index('static std::string Utf8ToCp1252')) + 3
    s = s[:a] + s[b:]
    old = '''	if (aData.size() >= 3 && (unsigned char)aData[0] == 0xEF && (unsigned char)aData[1] == 0xBB && (unsigned char)aData[2] == 0xBF)
		aData = Utf8ToCp1252(aData.substr(3));'''
    assert s.count(old) == 1
    s = s.replace(old, '\taData = Sexy::TextFileToCp1252(aData);')
    s = s.replace('// Leer todo; si viene en UTF-8 con BOM (paks GOTY en otros idiomas) pasarlo a Windows-1252',
                  '// Leer todo; si viene en UTF-8/UTF-16 con BOM (paks GOTY en otros idiomas) pasarlo a Windows-1252')
    if '#include "Common.h"' not in s:
        s = s.replace('#include "paklib/PakInterface.h"\n', '#include "paklib/PakInterface.h"\n#include "Common.h"\n', 1)
    open(p, 'w', encoding='utf-8', newline='').write(s)
    print('ok SexyAppFramework/misc/DescParser.cpp')

# 4) ImageFont: pares de kerning con letras no ASCII (1 byte cada una, como el resto de la fuente)
patch('SexyAppFramework/graphics/ImageFont.cpp', [(
'''						std::wstring aWString = UTF8StringToWString(aPairsVector[i]);
						if (aWString.length() == 2)''',
'''						// R36S: el motor usa 1 byte por caracter; UTF8StringToWString tiraba excepcion con "\xE9" etc.
						std::wstring aWString = StringToWString(aPairsVector[i]);
						if (aWString.length() == 2)''')])

# 3) TodStringFile: LawnStrings.txt en UTF-16
patch('Sexy.TodLib/TodStringFile.cpp', [(
'''	aFileText[aSize] = '\\0';
	if (aSuccess)
	{
		aSuccess = TodStringListReadItems(aFileText);
	}''',
'''	aFileText[aSize] = '\\0';
	if (aSuccess)
	{
		// R36S: LawnStrings.txt de los paks en otros idiomas viene en UTF-16 -> Windows-1252
		std::string aText = Sexy::TextFileToCp1252(std::string(aFileText, aSize));
		aSuccess = TodStringListReadItems(aText.c_str());
	}''')])
