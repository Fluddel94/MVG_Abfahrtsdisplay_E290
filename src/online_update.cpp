// online_update.cpp
// Versionsvergleich und Auswertung der GitHub-Weiterleitung (siehe
// online_update.h). Reine Datenlogik, native Tests in test_update.cpp.

#include "online_update.h"

// ------------------------------------------------------------
// Versionen
// ------------------------------------------------------------

// Nicht-negative Zahl ohne fuehrende Null (ausser "0"), ganzer Text
static bool parseNumber(const String& text, int& out) {
  if (text.length() == 0 || text.length() > 6) return false;
  if (text.length() > 1 && text[0] == '0') return false;
  int value = 0;
  for (unsigned int i = 0; i < text.length(); i++) {
    char c = text[i];
    if (c < '0' || c > '9') return false;
    value = value * 10 + (c - '0');
  }
  out = value;
  return true;
}

bool parseFwVersion(const String& text, FwVersion& out) {
  String t = text;
  if (t.length() > 0 && (t[0] == 'v' || t[0] == 'V')) t = t.substring(1);
  int plus = t.indexOf('+');
  if (plus >= 0) t = t.substring(0, plus);
  String pre = "";
  int dash = t.indexOf('-');
  if (dash >= 0) {
    pre = t.substring(dash + 1);
    t = t.substring(0, dash);
    if (pre.length() == 0) return false;
  }
  int dot1 = t.indexOf('.');
  int dot2 = dot1 < 0 ? -1 : t.indexOf('.', dot1 + 1);
  if (dot1 < 0 || dot2 < 0 || t.indexOf('.', dot2 + 1) >= 0) return false;
  FwVersion v;
  if (!parseNumber(t.substring(0, dot1), v.major)) return false;
  if (!parseNumber(t.substring(dot1 + 1, dot2), v.minor)) return false;
  if (!parseNumber(t.substring(dot2 + 1), v.patch)) return false;
  v.pre = pre;
  out = v;
  return true;
}

// Teil einer Vorab-Kennung: nur Ziffern?
static bool isNumeric(const String& s) {
  if (s.length() == 0) return false;
  for (unsigned int i = 0; i < s.length(); i++) {
    if (s[i] < '0' || s[i] > '9') return false;
  }
  return true;
}

// Vorab-Kennungen nach SemVer: Teile mit "." getrennt, Zahlen als Zahlen,
// Zahlen vor Text, weniger Teile vor mehr Teilen
static int comparePre(const String& a, const String& b) {
  int ia = 0, ib = 0;
  while (true) {
    bool endA = ia > (int)a.length();
    bool endB = ib > (int)b.length();
    if (endA || endB) return endA == endB ? 0 : (endA ? -1 : 1);
    int na = a.indexOf('.', ia);
    int nb = b.indexOf('.', ib);
    if (na < 0) na = a.length();
    if (nb < 0) nb = b.length();
    String pa = a.substring(ia, na);
    String pb = b.substring(ib, nb);
    bool numA = isNumeric(pa), numB = isNumeric(pb);
    int c;
    if (numA && numB) {
      c = pa.length() != pb.length() ? (pa.length() < pb.length() ? -1 : 1)
                                     : strcmp(pa.c_str(), pb.c_str());
    } else if (numA != numB) {
      c = numA ? -1 : 1;
    } else {
      c = strcmp(pa.c_str(), pb.c_str());
    }
    if (c != 0) return c < 0 ? -1 : 1;
    ia = na + 1;
    ib = nb + 1;
  }
}

int compareFwVersions(const FwVersion& a, const FwVersion& b) {
  if (a.major != b.major) return a.major < b.major ? -1 : 1;
  if (a.minor != b.minor) return a.minor < b.minor ? -1 : 1;
  if (a.patch != b.patch) return a.patch < b.patch ? -1 : 1;
  // Release ist neuer als jede Vorab-Version derselben Nummer
  if (a.pre.length() == 0 || b.pre.length() == 0) {
    if (a.pre.length() == b.pre.length()) return 0;
    return a.pre.length() == 0 ? 1 : -1;
  }
  return comparePre(a.pre, b.pre);
}

// ------------------------------------------------------------
// GitHub
// ------------------------------------------------------------

String updateLatestUrl(const char* repository) {
  return "https://github.com/" + String(repository) + "/releases/latest";
}

String updateFirmwareUrl(const char* repository, const String& tag) {
  return "https://github.com/" + String(repository) + "/releases/download/" + tag + "/" +
         UPDATE_FIRMWARE_FILE;
}

String updateNotesUrl(const char* repository, const String& tag) {
  return "https://github.com/" + String(repository) + "/releases/tag/" + tag;
}

UpdateCheckResult evaluateLatestRelease(int httpCode, const String& location,
                                        const char* repository, const String& installed) {
  UpdateCheckResult r;
  if (httpCode <= 0) {
    r.status = UPDATE_NO_CONNECTION;
    return r;
  }
  if (httpCode == 404) {
    r.status = UPDATE_NOT_FOUND;
    return r;
  }
  if (httpCode != 301 && httpCode != 302 && httpCode != 303 && httpCode != 307) {
    r.status = UPDATE_UNEXPECTED;
    return r;
  }

  // Weiterleitung auf .../<Repo>/releases/tag/<Tag> (Gross-/Kleinschreibung
  // des Repository-Namens kann abweichen, daher nur der Teil ab /releases)
  const String marker = "/releases/tag/";
  int pos = location.indexOf(marker);
  if (pos < 0) {
    String rest = location;
    if (rest.length() > 0 && rest[rest.length() - 1] == '/') rest = rest.substring(0, rest.length() - 1);
    const String end = "/releases";
    bool toList = rest.length() >= end.length() && rest.substring(rest.length() - end.length()) == end;
    r.status = toList ? UPDATE_NO_RELEASE : UPDATE_UNEXPECTED;
    return r;
  }
  String tag = location.substring(pos + marker.length());
  int cut = tag.indexOf('?');
  if (cut >= 0) tag = tag.substring(0, cut);
  cut = tag.indexOf('#');
  if (cut >= 0) tag = tag.substring(0, cut);
  // Nur einfache Tags (landen in der Download-Adresse)
  for (unsigned int i = 0; i < tag.length(); i++) {
    char c = tag[i];
    if (!isalnum((unsigned char)c) && c != '.' && c != '-' && c != '_' && c != '+') {
      r.status = UPDATE_UNEXPECTED;
      return r;
    }
  }
  FwVersion latest, current;
  if (!parseFwVersion(tag, latest)) {
    r.status = UPDATE_UNEXPECTED;
    return r;
  }
  (void)repository;
  r.tag = tag;
  r.latest = tag[0] == 'v' || tag[0] == 'V' ? tag.substring(1) : tag;
  if (!parseFwVersion(installed, current)) {
    r.status = UPDATE_AVAILABLE;   // unbekannte eigene Version: anbieten
    return r;
  }
  int c = compareFwVersions(latest, current);
  r.status = c > 0 ? UPDATE_AVAILABLE : (c == 0 ? UPDATE_CURRENT : UPDATE_NEWER_INSTALLED);
  return r;
}

const char* updateStatusName(UpdateCheckStatus status) {
  switch (status) {
    case UPDATE_AVAILABLE: return "available";
    case UPDATE_CURRENT: return "current";
    case UPDATE_NEWER_INSTALLED: return "newer";
    case UPDATE_NO_RELEASE: return "none";
    case UPDATE_NOT_FOUND: return "notfound";
    case UPDATE_NO_CONNECTION: return "offline";
    default: return "error";
  }
}
