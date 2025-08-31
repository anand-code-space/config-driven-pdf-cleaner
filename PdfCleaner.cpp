#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>
#include <fstream>
#include <regex>
#include <algorithm>
#include <map>

class SimplePDFMetadataCleaner {
private:
    std::unordered_set<std::string> fieldsToRemove;
    
public:
    SimplePDFMetadataCleaner() {
        // Default sensitive metadata fields to remove (based on user requirements)
        fieldsToRemove = {
            "Author", "Creator", "Producer", 
            "CreationDate", "ModDate", "CreateDate", "ModifyDate", "LastPrinted",
            "Comments", "Subject",
            "Keywords", "Title", 
            "Trapped", "Company", "Manager", "Category", "Template", "LastSavedBy",
            "Revision", "TotalEditingTime"
        };
    }
    
    void addFieldToRemove(const std::string& fieldName) {
        fieldsToRemove.insert(fieldName);
    }
    
    void setFieldsToRemove(const std::vector<std::string>& fields) {
        fieldsToRemove.clear();
        for (const auto& field : fields) {
            fieldsToRemove.insert(field);
        }
    }
    
    // Load fields to remove from a configuration file
    bool loadFieldsFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot open configuration file: " << filename << std::endl;
            return false;
        }
        
        fieldsToRemove.clear();
        std::string line;
        int lineCount = 0;
        
        std::cout << "Loading configuration from: " << filename << std::endl;
        
        while (std::getline(file, line)) {
            lineCount++;
            
            // Remove leading/trailing whitespace
            line.erase(0, line.find_first_not_of(" \t\r\n"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);
            
            // Skip empty lines and comments (lines starting with #)
            if (line.empty() || line[0] == '#') {
                continue;
            }
            
            // Handle comma-separated values on single line
            std::stringstream ss(line);
            std::string field;
            
            while (std::getline(ss, field, ',')) {
                // Trim whitespace from each field
                field.erase(0, field.find_first_not_of(" \t"));
                field.erase(field.find_last_not_of(" \t") + 1);
                
                if (!field.empty()) {
                    fieldsToRemove.insert(field);
                    std::cout << "Added field: " << field << std::endl;
                }
            }
        }
        
        file.close();
        
        std::cout << "Loaded " << fieldsToRemove.size() << " fields from " << filename << std::endl;
        return !fieldsToRemove.empty();
    }
    
    // Save current fields to a configuration file
    bool saveFieldsToFile(const std::string& filename) const {
        std::ofstream file(filename);
        if (!file.is_open()) {
            std::cerr << "Error: Cannot create configuration file: " << filename << std::endl;
            return false;
        }
        
        file << "# PDF Metadata Fields Configuration\n";
        file << "# Lines starting with # are comments\n";
        file << "# One field per line or comma-separated\n";
        file << "# Last updated: " << __DATE__ << " " << __TIME__ << "\n\n";
        
        for (const auto& field : fieldsToRemove) {
            file << field << "\n";
        }
        
        file.close();
        std::cout << "Saved " << fieldsToRemove.size() << " fields to " << filename << std::endl;
        return true;
    }
    
    // This approach works by parsing PDF as text and removing metadata entries
    bool cleansePDFText(const std::string& inputContent, std::string& outputContent) {
        outputContent = inputContent;
        int removedCount = 0;
        
        std::cout << "Scanning PDF content for metadata..." << std::endl;
        
        // Look for PDF info dictionary patterns
        // Pattern 1: /Field (Value)
        for (const auto& field : fieldsToRemove) {
            std::string pattern1 = "/" + field + "\\s*\\([^)]*\\)";
            std::regex regex1(pattern1, std::regex_constants::icase);
            
            if (std::regex_search(outputContent, regex1)) {
                outputContent = std::regex_replace(outputContent, regex1, "");
                std::cout << "Removed field: " << field << " (pattern 1)" << std::endl;
                removedCount++;
            }
            
            // Pattern 2: /Field <hex_string>
            std::string pattern2 = "/" + field + "\\s*<[^>]*>";
            std::regex regex2(pattern2, std::regex_constants::icase);
            
            if (std::regex_search(outputContent, regex2)) {
                outputContent = std::regex_replace(outputContent, regex2, "");
                std::cout << "Removed field: " << field << " (pattern 2)" << std::endl;
                removedCount++;
            }
            
            // Pattern 3: /Field [array]
            std::string pattern3 = "/" + field + "\\s*\\[[^\\]]*\\]";
            std::regex regex3(pattern3, std::regex_constants::icase);
            
            if (std::regex_search(outputContent, regex3)) {
                outputContent = std::regex_replace(outputContent, regex3, "");
                std::cout << "Removed field: " << field << " (pattern 3)" << std::endl;
                removedCount++;
            }
            
            // Pattern 4: /Field /Value
            std::string pattern4 = "/" + field + "\\s*/\\w+";
            std::regex regex4(pattern4, std::regex_constants::icase);
            
            if (std::regex_search(outputContent, regex4)) {
                outputContent = std::regex_replace(outputContent, regex4, "");
                std::cout << "Removed field: " << field << " (pattern 4)" << std::endl;
                removedCount++;
            }
        }
        
        // Remove XMP metadata blocks (XML-based metadata)
        // Using [\s\S] instead of . to match newlines (dotall equivalent)
        std::regex xmpRegex(R"(<\?xpacket[\s\S]*?<\/x:xmpmeta>)", 
                           std::regex_constants::icase);
        if (std::regex_search(outputContent, xmpRegex)) {
            outputContent = std::regex_replace(outputContent, xmpRegex, "");
            std::cout << "Removed XMP metadata block" << std::endl;
            removedCount++;
        }
        
        // Remove Adobe XMP metadata
        std::regex adobeXmpRegex(R"(adobe:ns:meta[\s\S]*?</rdf:RDF>)", 
                                std::regex_constants::icase);
        if (std::regex_search(outputContent, adobeXmpRegex)) {
            outputContent = std::regex_replace(outputContent, adobeXmpRegex, "");
            std::cout << "Removed Adobe XMP metadata" << std::endl;
            removedCount++;
        }
        
        std::cout << "Total metadata entries removed: " << removedCount << std::endl;
        return removedCount > 0;
    }
    
    // Analyze PDF content and show found metadata
    void analyzeMetadata(const std::string& content) {
        std::cout << "\n=== PDF Metadata Analysis ===" << std::endl;
        std::map<std::string, std::string> foundMetadata;
        
        // Look for common metadata patterns
        for (const auto& field : fieldsToRemove) {
            // Pattern: /Field (Value)
            std::string pattern = "/" + field + "\\s*\\(([^)]*)\\)";
            std::regex regex(pattern, std::regex_constants::icase);
            std::smatch match;
            
            if (std::regex_search(content, match, regex)) {
                std::string value = match[1].str();
                // Clean up common PDF escape sequences
                value = std::regex_replace(value, std::regex("\\\\n"), "\n");
                value = std::regex_replace(value, std::regex("\\\\r"), "\r");
                value = std::regex_replace(value, std::regex("\\\\t"), "\t");
                
                foundMetadata[field] = value;
            }
        }
        
        if (foundMetadata.empty()) {
            std::cout << "No readable metadata found or PDF is encrypted/compressed" << std::endl;
        } else {
            for (const auto& pair : foundMetadata) {
                std::cout << pair.first << ": " << pair.second << std::endl;
            }
        }
        
        // Check for XMP metadata
        if (content.find("<?xpacket") != std::string::npos) {
            std::cout << "XMP metadata found" << std::endl;
        }
        
        std::cout << "================================" << std::endl;
    }
    
    void printFieldsToRemove() const {
        std::cout << "\nFields configured for removal:" << std::endl;
        for (const auto& field : fieldsToRemove) {
            std::cout << "  - " << field << std::endl;
        }
        std::cout << std::endl;
    }
};

// Function to create custom configuration files for paystub cleaning
void createSampleConfigFiles() {
    // Create paystub-specific configuration
    std::ofstream paystub("paystub_clean.conf");
    paystub << "# Paystub PDF Metadata Cleaner Configuration\n";
    paystub << "# Removes sensitive metadata from payroll documents\n\n";
    paystub << "# User-specified fields to remove:\n";
    paystub << "Author\n";
    paystub << "# Timestamps (all date-related fields)\n";
    paystub << "CreationDate, ModDate, CreateDate, ModifyDate, LastPrinted\n";
    paystub << "Comments\n";
    paystub << "Keywords\n";
    paystub << "# Additional hidden/tracking metadata\n";
    paystub << "Creator, Producer, Title, Subject\n";
    paystub << "Company, Category\n";
    paystub << "# Custom properties that might contain sensitive info\n";
    paystub << "CustomProperty1, CustomProperty2, CustomProperty3\n";
    paystub.close();
    
    // Create minimal.conf
    std::ofstream minimal("minimal.conf");
    minimal << "# Minimal PDF Metadata Cleaner Configuration\n";
    minimal << "# User-specified fields only\n\n";
    minimal << "Author\n";
    minimal << "CreationDate, ModDate\n";
    minimal << "Comments\n";
    minimal << "Keywords\n";
    minimal.close();
    
    // Create maximum.conf for maximum privacy
    std::ofstream maximum("maximum_privacy.conf");
    maximum << "# Maximum Privacy PDF Metadata Cleaner Configuration\n";
    maximum << "# Removes ALL possible identifying metadata\n\n";
    maximum << "# User-specified core fields\n";
    maximum << "Author, Creator, Producer\n";
    maximum << "# All timestamps\n";
    maximum << "CreationDate, ModDate, CreateDate, ModifyDate, LastPrinted\n";
    maximum << "Comments, Subject, Keywords, Title\n";
    maximum << "# Corporate/System metadata\n";
    maximum << "Company, Manager, Category, Template\n";
    maximum << "# Version control and tracking\n";
    maximum << "LastSavedBy, Revision, TotalEditingTime\n";
    maximum << "# PDF technical metadata\n";
    maximum << "Trapped\n";
    maximum << "# Custom properties (common in payroll systems)\n";
    maximum << "CustomProperty1, CustomProperty2, CustomProperty3\n";
    maximum << "CustomProperty4, CustomProperty5\n";
    maximum.close();
    
    std::cout << "Created paystub-specific configuration files:\n";
    std::cout << "  - paystub_clean.conf (user-specified fields)\n";
    std::cout << "  - minimal.conf (basic privacy)\n";
    std::cout << "  - maximum_privacy.conf (maximum privacy)\n\n";
}

// Read PDF content from file or return actual paystub PDF content
std::string createSamplePDFContent(const std::string& filename = "") {
    // If filename is provided, try to read from file first
    if (!filename.empty()) {
        std::ifstream file(filename, std::ios::binary);
        if (file.is_open()) {
            std::cout << "Reading PDF content from file: " << filename << std::endl;
            
            // Get file size
            file.seekg(0, std::ios::end);
            size_t fileSize = file.tellg();
            file.seekg(0, std::ios::beg);
            
            // Read entire file into string
            std::string content;
            content.reserve(fileSize);
            content.assign((std::istreambuf_iterator<char>(file)), 
                          std::istreambuf_iterator<char>());
            
            file.close();
            
            std::cout << "Successfully loaded " << fileSize << " bytes from " << filename << std::endl;
            
            // Basic PDF validation
            if (content.substr(0, 4) == "%PDF") {
                std::cout << "Valid PDF header detected" << std::endl;
                return content;
            } else {
                std::cerr << "Warning: File doesn't appear to be a valid PDF (missing %PDF header)" << std::endl;
                std::cout << "First 20 characters: " << content.substr(0, 20) << std::endl;
                return content; // Return anyway, might still work
            }
        } else {
            std::cerr << "Warning: Cannot open file '" << filename << "'. Using sample content instead." << std::endl;
        }
    }
    
    // Create realistic paystub PDF content with metadata that needs cleaning
    std::string paystubContent = R"(%PDF-1.4
1 0 obj
<<
/Type /Catalog
/Pages 2 0 R
/Metadata 3 0 R
>>
endobj

2 0 obj
<<
/Type /Pages
/Kids [4 0 R]
/Count 1
>>
endobj

3 0 obj
<<
/Type /Metadata
/Subtype /XML
/Length 892
>>
stream
<?xpacket begin='' id='W5M0MpCehiHzreSzNTczkc9d'?>
<x:xmpmeta xmlns:x='adobe:ns:meta/'>
<rdf:RDF xmlns:rdf='http://www.w3.org/1999/02/22-rdf-syntax-ns#'>
<rdf:Description rdf:about=''
  xmlns:dc='http://purl.org/dc/elements/1.1/'
  xmlns:pdf='http://ns.adobe.com/pdf/1.3/'>
  <dc:creator>HR Payroll System v2.3</dc:creator>
  <dc:title>Employee Paystub - JORDYN ELLIS</dc:title>
  <dc:subject>Confidential Payroll Document</dc:subject>
  <dc:keywords>paystub, payroll, salary, confidential, henry ford hospital</dc:keywords>
  <pdf:Producer>Adobe PDF Library 15.0</pdf:Producer>
</rdf:Description>
</rdf:RDF>
</x:xmpmeta>
<?xpacket end='w'?>
endstream
endobj

4 0 obj
<<
/Type /Page
/Parent 2 0 R
/MediaBox [0 0 612 792]
/Contents 5 0 R
>>
endobj

5 0 obj
<<
/Length 2456
>>
stream
BT
/F1 12 Tf
50 750 Td
(HENRY FORD HOSPITAL) Tj
0 -15 Td
(313-916-2600) Tj
0 -15 Td
(2799 W GRAND BLVD) Tj
0 -15 Td
(DETROIT, MI 48202) Tj

200 0 Td
(Social Security Number: XXX-XX-4268) Tj
0 -15 Td
(Taxable Marital Status: Single) Tj

-200 -45 Td
(Earnings Statement) Tj
0 -30 Td
(Period Beginning: 07/06/2025) Tj
0 -15 Td
(Period Ending: 07/19/2025) Tj
0 -15 Td
(Pay Date: 07/25/2025) Tj

300 45 Td
(JORDYN ELLIS) Tj
0 -15 Td
(8506 STOUT ST) Tj
0 -15 Td
(DETROIT, MI 48228) Tj

-300 -75 Td
(Earnings) Tj
100 0 Td
(Rate) Tj
50 0 Td
(Hours) Tj
50 0 Td
(Amount) Tj
100 0 Td
(Year To Date) Tj

-300 -20 Td
(Regular) Tj
100 0 Td
(24.36) Tj
50 0 Td
(76,240.71) Tj

-150 -15 Td
(Overtime) Tj
100 0 Td
(48.72) Tj
50 0 Td
(304.50) Tj

-150 -30 Td
(Gross Pay) Tj
200 0 Td
(77,197.91) Tj

-200 -45 Td
(Deductions) Tj
0 -20 Td
(Social Security Tax: -140.08) Tj
0 -15 Td
(Federal Income Tax: -192.72) Tj
0 -15 Td
(Medicare Tax: -32.76) Tj
0 -15 Td
(Michigan State Tax: -58.10) Tj
0 -15 Td
(Detroit City Tax: -25.45) Tj

0 -45 Td
(Net Pay: $2,462.98) Tj

0 -60 Td
(NON-NEGOTIABLE) Tj
ET
endstream
endobj

6 0 obj
<<
/Type /Info
/Author (HR Department - HENRY FORD HOSPITAL)
/Creator (Payroll Management System v2.3.1)
/Producer (Adobe PDF Library 15.0.4)
/Title (Paystub - JORDYN ELLIS - Pay Period 07/06/2025 to 07/19/2025)
/Subject (Employee Payroll Statement - Confidential Document)
/Keywords (paystub, payroll, salary, employee, confidential, henry ford hospital, detroit)
/CreationDate (D:20250725080000-05'00')
/ModDate (D:20250725080030-05'00')
/Company (Henry Ford Health System)
/Category (Payroll Documents)
/Comments (Generated automatically by payroll system. Contains sensitive financial information.)
/CustomProperty1 (Employee ID: EMP001234)
/CustomProperty2 (Department: 062)
/CustomProperty3 (Generated by user: payroll_admin)
>>
endobj

7 0 obj
<<
/Type /ExtGState
/BM /Normal
>>
endobj

xref
0 8
0000000000 65535 f 
0000000010 00000 n 
0000000079 00000 n 
0000000136 00000 n 
0000001058 00000 n 
0000001135 00000 n 
0000003642 00000 n 
0000004372 00000 n 
trailer
<<
/Size 8
/Root 1 0 R
/Info 6 0 R
>>
startxref
4421
%%EOF)";
    
    // Also save paystub content to a file for testing
    if (filename.empty()) {
        std::ofstream sampleFile("paystub_sample.pdf", std::ios::binary);
        if (sampleFile.is_open()) {
            sampleFile << paystubContent;
            sampleFile.close();
            std::cout << "Created paystub_sample.pdf file for testing" << std::endl;
        }
        std::cout << "Using realistic paystub PDF content" << std::endl;
    }
    
    return paystubContent;
}

int main() {
    std::cout << "PDF Metadata Cleaner (Online Editor Compatible)\n" << std::endl;
    
    // Create sample configuration files for demonstration
    createSampleConfigFiles();
    
    SimplePDFMetadataCleaner cleaner;
    
    // Try to read from actual PDF file, fallback to paystub content
    std::string inputFilename;
    std::cout << "Checking for input PDF files..." << std::endl;
    
    // List of paystub/document filenames to try
    std::vector<std::string> possibleFiles = {
        "Paystub_01k3set1fa1dmwptv9q7wm9zhp_2025-08-28.pdf", // User's actual file
        "paystub.pdf", "payroll.pdf", "salary.pdf",
        "input.pdf", "test.pdf", "document.pdf"
    };
    
    std::string samplePDF;
    bool foundFile = false;
    
    // Try to find an existing PDF file
    for (const auto& filename : possibleFiles) {
        std::ifstream testFile(filename);
        if (testFile.good()) {
            testFile.close();
            std::cout << "Found PDF file: " << filename << std::endl;
            samplePDF = createSamplePDFContent(filename);
            inputFilename = filename;
            foundFile = true;
            break;
        }
    }
    
    // If no file found, create realistic paystub sample content
    if (!foundFile) {
        std::cout << "No existing PDF files found. Creating paystub sample content..." << std::endl;
        samplePDF = createSamplePDFContent(); // Creates paystub_sample.pdf
        inputFilename = "paystub_sample.pdf";
    }
    
    std::cout << "=== Original PDF Analysis ===" << std::endl;
    cleaner.analyzeMetadata(samplePDF);
    
    // Test 1: Load paystub-specific configuration
    std::cout << "\n=== Loading Paystub Configuration ===" << std::endl;
    if (cleaner.loadFieldsFromFile("paystub_clean.conf")) {
        std::cout << "Paystub configuration loaded successfully!" << std::endl;
        cleaner.printFieldsToRemove();
        
        std::string cleanedPDF;
        if (cleaner.cleansePDFText(samplePDF, cleanedPDF)) {
            std::cout << "Paystub metadata cleaning completed!" << std::endl;
            
            // Save cleaned PDF to file
            std::string outputFilename = "cleaned_"+inputFilename;
            std::ofstream outputFile(outputFilename, std::ios::binary);
            if (outputFile.is_open()) {
                outputFile << cleanedPDF;
                outputFile.close();
                std::cout << "Cleaned PDF saved as: " << outputFilename << std::endl;
            }
        }
        
        std::cout << "\n=== Cleaned PDF Analysis ===" << std::endl;
        cleaner.analyzeMetadata(cleanedPDF);
    }
    
    // Test 2: Try different configuration files
    std::cout << "\n=== Testing Different Configurations ===" << std::endl;
    
    std::vector<std::string> configFiles = {"minimal.conf", "maximum.conf"};
    
    for (const auto& configFile : configFiles) {
        SimplePDFMetadataCleaner testCleaner;
        std::cout << "\n--- Testing with " << configFile << " ---" << std::endl;
        
        if (testCleaner.loadFieldsFromFile(configFile)) {
            std::string result;
            testCleaner.cleansePDFText(samplePDF, result);
            
            std::cout << "Size reduction: " 
                      << (samplePDF.length() - result.length()) 
                      << " bytes" << std::endl;
        }
    }
    
    // Test 3: Save current configuration
    std::cout << "\n=== Saving Configuration ===" << std::endl;
    SimplePDFMetadataCleaner saveCleaner;
    // Add some custom fields
    saveCleaner.addFieldToRemove("CustomField1");
    saveCleaner.addFieldToRemove("CustomField2");
    
    if (saveCleaner.saveFieldsToFile("custom.conf")) {
        std::cout << "Custom configuration saved!" << std::endl;
    }
    
    // Demonstrate size comparison
    std::cout << "\n=== Final Results ===" << std::endl;
    std::cout << "Original size: " << samplePDF.length() << " bytes" << std::endl;
    
    // Show usage instructions for real files
    std::cout << "\n=== Usage Instructions ===" << std::endl;
    std::cout << "File handling:" << std::endl;
    std::cout << "1. Place your PDF file in the same directory with names like:" << std::endl;
    std::cout << "   input.pdf, test.pdf, document.pdf" << std::endl;
    std::cout << "2. The program will automatically detect and process it" << std::endl;
    std::cout << "3. Cleaned files are saved with 'cleaned_' prefix" << std::endl;
    std::cout << "\nConfiguration file formats supported:" << std::endl;
    std::cout << "1. One field per line:" << std::endl;
    std::cout << "   Author" << std::endl;
    std::cout << "   Creator" << std::endl;
    std::cout << "2. Comma-separated on single line:" << std::endl;
    std::cout << "   Author, Creator, Producer" << std::endl;
    std::cout << "3. Comments with # symbol" << std::endl;
    std::cout << "4. Empty lines ignored" << std::endl;
    std::cout << "\nFor custom PDF files:" << std::endl;
    std::cout << "  std::string content = createSamplePDFContent(\"your_file.pdf\");" << std::endl;
    
    return 0;
}
