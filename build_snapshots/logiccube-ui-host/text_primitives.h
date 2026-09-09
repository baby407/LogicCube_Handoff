void drawText(
  int x,
  int y,
  const String &text,
  uint16_t color,
  uint16_t bg,
  int size
) {

  int cursorX = x;
  int cursorY = y;


  for (
    uint16_t i = 0;
    i < text.length();
    i++
  ) {

    char c = text[i];


    if (c == '\n') {

      cursorX = x;
      cursorY += 10 * size;

      continue;
    }


    drawChar(
      cursorX,
      cursorY,
      c,
      color,
      bg,
      size
    );


    cursorX += 6 * size;
  }
}

String fitText(
  String text,
  int maxChars
) {

  if (maxChars <= 3)
    return "";

  if (
    (int)text.length()
    <= maxChars
  )
    return text;


  return
    text.substring(
      0,
      maxChars - 3
    )
    + "...";
}