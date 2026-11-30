// go mod init js_downloader
// go run js_downloader.go https://example.com

package main

import (
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"path/filepath"
	"regexp"
	"strings"
	"sync"
	"time"
)

const outputDir = "downloaded_js"

func main() {
	// Check if a URL argument was provided
	if len(os.Args) < 2 {
		fmt.Printf("Usage: %s <target-url>\n", os.Args[0])
		fmt.Println("Example: go run js_downloader.go https://example.com")
		os.Exit(1)
	}

	targetURL := os.Args[1]

	fmt.Printf("fetching html from: %s\n", targetURL)

	// 1. Fetch the main webpage
	client := &http.Client{Timeout: 15 * time.Second}
	req, err := http.NewRequest("GET", targetURL, nil)
	if err != nil {
		fmt.Printf("Error creating request: %v\n", err)
		return
	}
	req.Header.Set("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) GoDownloader")

	resp, err := client.Do(req)
	if err != nil {
		fmt.Printf("Error fetching URL: %v\n", err)
		return
	}
	defer resp.Body.Close()

	bodyBytes, err := io.ReadAll(resp.Body)
	if err != nil {
		fmt.Printf("Error reading response body: %v\n", err)
		return
	}
	htmlContent := string(bodyBytes)

	// 2. Parse script URLs using standard library regex
	parsedBase, err := url.Parse(targetURL)
	if err != nil {
		fmt.Printf("Invalid base URL: %v\n", err)
		return
	}

	scriptURLs := extractScriptSources(htmlContent, parsedBase)
	if len(scriptURLs) == 0 {
		fmt.Println("No JavaScript files found in the static HTML.")
		return
	}

	fmt.Printf("Found %d unique JavaScript files. Downloading...\n", len(scriptURLs))

	// 3. Create output directory
	if err := os.MkdirAll(outputDir, 0755); err != nil {
		fmt.Printf("Error creating directory: %v\n", err)
		return
	}

	// 4. Download scripts concurrently
	var wg sync.WaitGroup
	for _, rawURL := range scriptURLs {
		wg.Add(1)
		go func(fileURL string) {
			defer wg.Done()
			downloadFile(client, fileURL)
		}(rawURL)
	}
	wg.Wait()

	fmt.Printf("\nDone! Files saved to ./%s/\n", outputDir)
}

// extractScriptSources searches for <script src="..."> tags and normalizes URLs
func extractScriptSources(html string, baseURL *url.URL) []string {
	re := regexp.MustCompile(`(?i)<script[^>]+src\s*=\s*["']([^"']+)["']`)
	matches := re.FindAllStringSubmatch(html, -1)

	uniqueMap := make(map[string]bool)
	var urls []string

	for _, match := range matches {
		if len(match) < 2 {
			continue
		}
		rawSrc := match[1]

		parsedScriptURL, err := url.Parse(rawSrc)
		if err != nil {
			continue
		}
		absoluteURL := baseURL.ResolveReference(parsedScriptURL).String()

		if !uniqueMap[absoluteURL] {
			uniqueMap[absoluteURL] = true
			urls = append(urls, absoluteURL)
		}
	}
	return urls
}

// downloadFile downloads an individual script and writes it to disk
func downloadFile(client *http.Client, fileURL string) {
	req, err := http.NewRequest("GET", fileURL, nil)
	if err != nil {
		fmt.Printf("[ERROR] %s: %v\n", fileURL, err)
		return
	}
	req.Header.Set("User-Agent", "Mozilla/5.0 GoDownloader")

	resp, err := client.Do(req)
	if err != nil {
		fmt.Printf("[FAIL] %s\n", fileURL)
		return
	}
	defer resp.Body.Close()

	if resp.StatusCode != http.StatusOK {
		fmt.Printf("[HTTP %d] %s\n", resp.StatusCode, fileURL)
		return
	}

	u, err := url.Parse(fileURL)
	if err != nil {
		return
	}
	filename := filepath.Base(u.Path)
	if filename == "" || filename == "." || filename == "/" || !strings.HasSuffix(filename, ".js") {
		filename = fmt.Sprintf("script_%d.js", time.Now().UnixNano())
	}

	outPath := filepath.Join(outputDir, filename)
	counter := 1
	for fileExists(outPath) {
		ext := filepath.Ext(filename)
		name := strings.TrimSuffix(filename, ext)
		outPath = filepath.Join(outputDir, fmt.Sprintf("%s_%d%s", name, counter, ext))
		counter++
	}

	out, err := os.Create(outPath)
	if err != nil {
		fmt.Printf("[ERROR creating file] %s: %v\n", outPath, err)
		return
	}
	defer out.Close()

	_, err = io.Copy(out, resp.Body)
	if err != nil {
		fmt.Printf("[ERROR writing file] %s: %v\n", outPath, err)
		return
	}

	fmt.Printf("[SAVED] %s\n", filename)
}

func fileExists(path string) bool {
	_, err := os.Stat(path)
	return err == nil
}