from macro_runtime import client

def macro(text):

    prompt = f"""
    Vervollständige folgendes Glossar.
    
    Für jede Zeile die mit einem : anfängt:
    1. Ermittle ein Sanskritwort, mit folgenden Eigenschaften
    1.1 dessen IAST Transliteration ohne diakritische Zeichen geschrieben gleich dem ersten Wort in der Zeile ist.
    1.2 dessen Bedeutung mit dem in den folgenden deutschen Wörtern angegebenen Sinn zusammenpasst.
    1.3 Wenn das Wort mit m endet wie फलम् dann schreibe फलं mit Anusvara. Ändere dann auch die IAST Transliteration entsprechend.
    
    Bilde dann eine neue Zeile mit dem Sanskrit-Wort in Devanagari am Anfang, dann : dann die korrekte IAST Transliteration
    des Sanskrit-Wortes, dann ohne Änderung die in der Originalzeile stehenden deutschen Glossen, alles in einer Zeile.
    Diese Zeile tritt an die Stelle der Eingabezeile.
    
    Sanskrit-Text:
    {text}
    """

    response = client.models.generate_content(
        model="gemini-3.5-flash",
        contents=prompt,
    )

    return (text + "\n" + response.text)
