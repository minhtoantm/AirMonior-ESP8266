# Security Guidelines

## ⚠️ Important: Protecting Your Credentials

This repository contains template files for configuration. **NEVER commit files with real credentials to GitHub!**

## Files That Should NEVER Be Committed

The following files contain sensitive information and are excluded via `.gitignore`:

### ESP8266 Firmware
- `src/config.cpp` - Contains WiFi credentials and Firebase auth
- `include/config.h` - Contains Firebase configuration

### Mobile App (Flutter)
- `mobile-app/lib/firebase_options.dart` - Firebase API keys
- `mobile-app/lib/core/firebase/firebase_config.dart` - Firebase configuration
- `mobile-app/android/app/google-services.json` - Android Firebase config
- `mobile-app/ios/Runner/GoogleService-Info.plist` - iOS Firebase config
- `mobile-app/macos/Runner/GoogleService-Info.plist` - macOS Firebase config

### Server Components
- `firebase_realtime_database_rules_with_custom_auth.json` - Firebase rules with secrets
- `.env` files - Environment variables
- Any files containing API keys, passwords, or tokens

## How to Use Template Files

### 1. Copy Template Files

```bash
# ESP8266 configuration
cp src/config.cpp.template src/config.cpp
cp include/config.h.template include/config.h

# Mobile app (if using)
cp mobile-app/lib/firebase_options.dart.template mobile-app/lib/firebase_options.dart
```

### 2. Fill in Your Credentials

Edit the copied files and replace placeholders:

```cpp
// src/config.cpp
const char* WIFI_SSID = "YOUR_WIFI_SSID";        // ← Replace this
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD"; // ← Replace this

// include/config.h
#define FIREBASE_HOST "YOUR_PROJECT_ID.firebaseio.com"  // ← Replace this
#define FIREBASE_AUTH "YOUR_FIREBASE_DATABASE_SECRET"   // ← Replace this
```

### 3. Verify .gitignore

Before committing, always verify that sensitive files are ignored:

```bash
# Check what will be committed
git status

# Verify .gitignore is working
git check-ignore src/config.cpp
# Should output: src/config.cpp
```

## What to Do If You Accidentally Commit Credentials

If you accidentally commit sensitive information:

### 1. Immediately Rotate Credentials

- Change WiFi password (if exposed)
- Regenerate Firebase database secret
- Revoke and regenerate API keys
- Update OTA password

### 2. Remove from Git History

```bash
# Remove file from git history (use with caution!)
git filter-branch --force --index-filter \
  "git rm --cached --ignore-unmatch src/config.cpp" \
  --prune-empty --tag-name-filter cat -- --all

# Force push (WARNING: This rewrites history!)
git push origin --force --all
```

### 3. Verify Removal

Check that the file is no longer in history:

```bash
git log --all --full-history -- src/config.cpp
```

## Best Practices

### ✅ DO

- Use template files as starting point
- Keep credentials in local files only
- Use environment variables for server deployments
- Regularly rotate passwords and API keys
- Use strong, unique passwords
- Enable two-factor authentication on Firebase
- Review commits before pushing

### ❌ DON'T

- Commit files with real credentials
- Share credentials in issues or pull requests
- Use default passwords in production
- Hardcode credentials in source code
- Commit `.env` files
- Push to public repositories without checking

## Firebase Security

### Database Rules

Always use proper Firebase Realtime Database rules:

```json
{
  "rules": {
    "air-quality": {
      "$device_id": {
        ".read": "auth != null",
        ".write": "auth != null"
      }
    }
  }
}
```

### API Key Restrictions

In Firebase Console:
1. Go to APIs & Services > Credentials
2. Select your API key
3. Add application restrictions
4. Add API restrictions

## OTA Security

Change the default OTA password in `platformio.ini`:

```ini
upload_flags =
    --port=8266
    --auth=YOUR_STRONG_PASSWORD  # Use a strong password!
```

## WiFi Security

- Use WPA2 or WPA3 encryption
- Use strong WiFi password
- Consider using a separate IoT network
- Disable WPS on your router

## Reporting Security Issues

If you discover a security vulnerability:

1. **DO NOT** open a public issue
2. Email the maintainer directly
3. Provide details of the vulnerability
4. Allow time for a fix before public disclosure

## Additional Resources

- [Firebase Security Rules](https://firebase.google.com/docs/database/security)
- [ESP8266 Security Best Practices](https://arduino-esp8266.readthedocs.io/en/latest/faq/readme.html#security)
- [OWASP IoT Security](https://owasp.org/www-project-internet-of-things/)

## License

This security guide is part of the ESP8266 Air Quality Monitor project and is licensed under the MIT License.

