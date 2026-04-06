#include <iostream>
#include <memory>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>
#include <map>
#include <algorithm>

#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/backend/Postgres.h>

namespace dbo = Wt::Dbo;

class Publisher
{
public:
    std::string name;

    template<class Action>
    void persist(Action& a)
    {
        dbo::field(a, name, "name");
    }
};

class Book
{
public:
    std::string title;
    dbo::ptr<Publisher> publisher;

    template<class Action>
    void persist(Action& a)
    {
        dbo::field(a, title, "title");
        dbo::belongsTo(a, publisher, "id_publisher");
    }
};

class Shop
{
public:
    std::string name;

    template<class Action>
    void persist(Action& a)
    {
        dbo::field(a, name, "name");
    }
};

class Stock
{
public:
    int count;
    dbo::ptr<Book> book;
    dbo::ptr<Shop> shop;

    template<class Action>
    void persist(Action& a)
    {
        dbo::field(a, count, "count");
        dbo::belongsTo(a, book, "id_book");
        dbo::belongsTo(a, shop, "id_shop");
    }
};

class Sale
{
public:
    double price;
    Wt::WDate date_sale;
    int count;
    dbo::ptr<Stock> stock;

    template<class Action>
    void persist(Action& a)
    {
        dbo::field(a, price, "price");
        dbo::field(a, date_sale, "date_sale");
        dbo::field(a, count, "count");
        dbo::belongsTo(a, stock, "id_stock");
    }
};

class DatabaseManager
{
private:
    std::string host;
    std::string port;
    std::string dbName;
    std::string userName;
    std::string password;

public:
    DatabaseManager(const std::string& host_, const std::string& port_,
                    const std::string& dbName_, const std::string& userName_,
                    const std::string& password_)
        : host(host_), port(port_), dbName(dbName_), userName(userName_), password(password_) {}

    std::string getConnectionString(bool useDbName = true) const
    {
        std::ostringstream conn;
        conn << "host=" << host
             << " port=" << port
             << " user=" << userName
             << " password=" << password;
        if (useDbName)
        {
            conn << " dbname=" << dbName;
        }
        return conn.str();
    }

    bool ensureDatabaseExists()
    {
        // First, check if the database exists
        try
        {
            auto testPg = std::make_unique<dbo::backend::Postgres>(getConnectionString(true));
            dbo::Session testSession;
            testSession.setConnection(std::move(testPg));
            std::cout << "[OK] Database '" << dbName << "' already exists" << std::endl;
            return true;
        } catch (const std::exception& e)
        {
            std::string err = e.what();
            if (err.find("does not exist") != std::string::npos)
            {
                std::cout << "[WARN] Database '" << dbName << "' not found. Creating..." << std::endl;
                return createDatabase();
            } else
            {
                std::cerr << "[ERROR] Failed to check database: " << e.what() << std::endl;
                return false;
            }
        }
    }

    bool createDatabase()
    {
        try
        {
            auto adminPg = std::make_unique<dbo::backend::Postgres>(getConnectionString(false));
            dbo::Session adminSession;
            adminSession.setConnection(std::move(adminPg));

            dbo::Transaction transaction(adminSession);

            std::string createDbQuery = "CREATE DATABASE \"" + dbName + "\"";
            adminSession.execute(createDbQuery);
            transaction.commit();

            std::cout << "[OK] Database '" << dbName << "' successfully created!" << std::endl;
            return true;

        }
        catch (const std::exception& e)
        {
            std::cerr << "[ERROR] Failed to create database: " << e.what() << std::endl;
            std::cerr << "\nPossible reasons:" << std::endl;
            std::cerr << "  1. User '" << userName << "' has no privileges to create database" << std::endl;
            std::cerr << "  2. Database '" << dbName << "' already exists (but we didn't detect it)" << std::endl;
            std::cerr << "  3. PostgreSQL server is not running" << std::endl;
            return false;
        }
    }
};

void printSeparator()
{
    std::cout << "============================================================" << std::endl;
}

void printHeader(const std::string& title)
{
    printSeparator();
    std::cout << title << std::endl;
    printSeparator();
}

void showAllPublishers(dbo::Session& session)
{
    dbo::Transaction transaction(session);
    auto publishers = session.find<Publisher>();

    std::cout << "\n[PUBLISHERS LIST]:" << std::endl;
    int count = 0;
    for (const auto& pub : publishers)
    {
        std::cout << "  ID: " << pub.id() << ", Name: " << pub->name << std::endl;
        count++;
    }
    if (count == 0) std::cout << "  (no data)" << std::endl;
}

void showAllBooks(dbo::Session& session)
{
    dbo::Transaction transaction(session);
    auto books = session.find<Book>();

    std::cout << "\n[BOOKS LIST]:" << std::endl;
    int count = 0;
    for (const auto& book : books)
    {
        std::string publisherName = book->publisher ? book->publisher->name : "Not specified";
        std::cout << "  ID: " << book.id()
                  << ", Title: " << book->title
                  << ", Publisher: " << publisherName << std::endl;
        count++;
    }
    if (count == 0) std::cout << "  (no data)" << std::endl;
}

void showAllShops(dbo::Session& session)
{
    dbo::Transaction transaction(session);
    auto shops = session.find<Shop>();

    std::cout << "\n[SHOPS LIST]:" << std::endl;
    int count = 0;
    for (const auto& shop : shops)
    {
        std::cout << "  ID: " << shop.id() << ", Name: " << shop->name << std::endl;
        count++;
    }
    if (count == 0) std::cout << "  (no data)" << std::endl;
}

void showAllStock(dbo::Session& session)
{
    dbo::Transaction transaction(session);
    auto stocks = session.find<Stock>();

    std::cout << "\n[STOCK LIST]:" << std::endl;
    int count = 0;
    for (const auto& stock : stocks)
    {
        std::string bookTitle = stock->book ? stock->book->title : "Unknown";
        std::string shopName = stock->shop ? stock->shop->name : "Unknown";
        std::cout << "  ID: " << stock.id()
                  << ", Book: " << bookTitle
                  << ", Shop: " << shopName
                  << ", Quantity: " << stock->count << std::endl;
        count++;
    }
    if (count == 0) std::cout << "  (no data)" << std::endl;
}

void showAllSales(dbo::Session& session)
{
    dbo::Transaction transaction(session);
    auto sales = session.find<Sale>();

    std::cout << "\n[SALES LIST]:" << std::endl;
    int count = 0;
    for (const auto& sale : sales)
    {
        std::cout << "  ID: " << sale.id()
                  << ", Price: " << std::fixed << std::setprecision(2) << sale->price
                  << ", Date: " << sale->date_sale.toString()
                  << ", Quantity: " << sale->count
                  << ", Stock ID: " << (sale->stock ? sale->stock.id() : -1) << std::endl;
        count++;
    }
    if (count == 0) std::cout << "  (no data)" << std::endl;
}

void demonstrateComplexQueries(dbo::Session& session)
{
    dbo::Transaction transaction(session);
    printHeader("COMPLEX QUERIES");

    auto publisher = session.find<Publisher>().where("name = ?").bind("Piter Publishing").limit(1).resultValue();
    if (publisher) {
        auto booksFromPiter = session.find<Book>().where("id_publisher = ?").bind(publisher.id());
        std::cout << "\n[Books from 'Piter Publishing']:" << std::endl;
        int count = 0;
        for (const auto& book : booksFromPiter)
        {
            std::cout << "  - " << book->title << std::endl;
            count++;
        }
        if (count == 0) std::cout << "  (no books)" << std::endl;
    }

    std::cout << "\n[Total books per shop]:" << std::endl;
    auto shops = session.find<Shop>();
    for (const auto& shop : shops) {
        auto stocks = session.find<Stock>().where("id_shop = ?").bind(shop.id());
        int totalCount = 0;
        for (const auto& stock : stocks)
        {
            totalCount += stock->count;
        }
        std::cout << "  " << shop->name << ": " << totalCount << " copies" << std::endl;
    }

    std::cout << "\n[Revenue by shop]:" << std::endl;
    for (const auto& shop : shops) {
        double revenue = 0.0;
        auto stocks = session.find<Stock>().where("id_shop = ?").bind(shop.id());
        for (const auto& stock : stocks)
        {
            auto sales = session.find<Sale>().where("id_stock = ?").bind(stock.id());
            for (const auto& sale : sales)
            {
                revenue += sale->price * sale->count;
            }
        }
        std::cout << "  " << shop->name << ": " << std::fixed << std::setprecision(2)
                  << revenue << " RUB" << std::endl;
    }

    std::cout << "\n[BEST SELLING BOOK]:" << std::endl;
    std::map<std::string, int> bookSales;
    auto allSales = session.find<Sale>();
    for (const auto& sale : allSales)
    {
        if (sale->stock && sale->stock->book)
        {

            std::string bookTitle = sale->stock->book->title;
            bookSales[bookTitle] += sale->count;
        }
    }


    if (!bookSales.empty())
    {
        auto maxIt = std::max_element(bookSales.begin(), bookSales.end(),
            [](const auto& a, const auto& b) { return a.second < b.second; });
        std::cout << "  \"" << maxIt->first << "\" — sold " << maxIt->second << " copies" << std::endl;
    } else
    {
        std::cout << "  (no sales data)" << std::endl;
    }
}

void populateTestData(dbo::Session& session)
{
    printHeader("STEP 1: INSERTING TEST DATA (CREATE)");

    {
        dbo::Transaction transaction(session);


        if (session.find<Publisher>().resultList().size() > 0)
        {
            std::cout << "[WARN] Data already exists, skipping insertion..." << std::endl;
            return;
        }

        auto pub1 = session.addNew<Publisher>();
        pub1.modify()->name = "Piter Publishing";

        auto pub2 = session.addNew<Publisher>();
        pub2.modify()->name = "Eksmo";

        auto pub3 = session.addNew<Publisher>();
        pub3.modify()->name = "DMK Press";

        transaction.commit();
        std::cout << "[OK] Added 3 publishers" << std::endl;
    }

    {
        dbo::Transaction transaction(session);

        auto shop1 = session.addNew<Shop>();
        shop1.modify()->name = "Book World (Tverskaya)";

        auto shop2 = session.addNew<Shop>();
        shop2.modify()->name = "Bukvoed (Nevsky)";

        auto shop3 = session.addNew<Shop>();
        shop3.modify()->name = "Chitay-Gorod (Leninsky)";

        transaction.commit();
        std::cout << "[OK] Added 3 shops" << std::endl;
    }

    {
        dbo::Transaction transaction(session);

        auto publisher = session.find<Publisher>().where("name = ?").bind("Piter Publishing").limit(1).resultValue();

        if (publisher) {
            auto book1 = session.addNew<Book>();
            book1.modify()->title = "C++ in 21 Days";
            book1.modify()->publisher = publisher;

            auto book2 = session.addNew<Book>();
            book2.modify()->title = "SQL for Beginners";
            book2.modify()->publisher = publisher;
        }

        auto publisherEksmo = session.find<Publisher>().where("name = ?").bind("Eksmo").limit(1).resultValue();
        if (publisherEksmo) {
            auto book3 = session.addNew<Book>();
            book3.modify()->title = "The Master and Margarita";
            book3.modify()->publisher = publisherEksmo;
        }

        auto publisherDmk = session.find<Publisher>().where("name = ?").bind("DMK Press").limit(1).resultValue();
        if (publisherDmk) {
            auto book4 = session.addNew<Book>();
            book4.modify()->title = "Python: The Complete Guide";
            book4.modify()->publisher = publisherDmk;
        }

        transaction.commit();
        std::cout << "[OK] Added 4 books" << std::endl;
    }

    {
        dbo::Transaction transaction(session);

        auto book1 = session.find<Book>().where("title = ?").bind("C++ in 21 Days").limit(1).resultValue();
        auto shop1 = session.find<Shop>().where("name = ?").bind("Book World (Tverskaya)").limit(1).resultValue();

        if (book1 && shop1) {
            auto stock1 = session.addNew<Stock>();
            stock1.modify()->count = 50;
            stock1.modify()->book = book1;
            stock1.modify()->shop = shop1;
        }

        auto book2 = session.find<Book>().where("title = ?").bind("SQL for Beginners").limit(1).resultValue();
        auto shop2 = session.find<Shop>().where("name = ?").bind("Bukvoed (Nevsky)").limit(1).resultValue();

        if (book2 && shop2) {
            auto stock2 = session.addNew<Stock>();
            stock2.modify()->count = 30;
            stock2.modify()->book = book2;
            stock2.modify()->shop = shop2;
        }

        auto book3 = session.find<Book>().where("title = ?").bind("The Master and Margarita").limit(1).resultValue();
        auto shop3 = session.find<Shop>().where("name = ?").bind("Chitay-Gorod (Leninsky)").limit(1).resultValue();

        if (book3 && shop3) {
            auto stock3 = session.addNew<Stock>();
            stock3.modify()->count = 20;
            stock3.modify()->book = book3;
            stock3.modify()->shop = shop3;
        }

        transaction.commit();
        std::cout << "[OK] Added 3 stock records" << std::endl;
    }

    {
        dbo::Transaction transaction(session);

        auto stocks = session.find<Stock>();
        int saleCount = 0;

        for (const auto& stock : stocks) {
            if (saleCount == 0) {
                auto sale = session.addNew<Sale>();
                sale.modify()->price = 850.50;
                sale.modify()->date_sale = Wt::WDate::currentDate();
                sale.modify()->count = 3;
                sale.modify()->stock = stock;
                saleCount++;

                auto sale2 = session.addNew<Sale>();
                sale2.modify()->price = 850.50;
                sale2.modify()->date_sale = Wt::WDate::currentDate().addDays(-1);
                sale2.modify()->count = 2;
                sale2.modify()->stock = stock;
                saleCount++;
            } else if (saleCount == 2) {
                auto sale = session.addNew<Sale>();
                sale.modify()->price = 1200.00;
                sale.modify()->date_sale = Wt::WDate::currentDate().addDays(-3);
                sale.modify()->count = 1;
                sale.modify()->stock = stock;
                saleCount++;
            }
        }

        transaction.commit();
        std::cout << "[OK] Added " << saleCount << " sales" << std::endl;
    }
  }
  void demonstrateUpdateOperations(dbo::Session& session)
  {
    printHeader("STEP 2: UPDATE OPERATIONS (UPDATE)");

    {
        dbo::Transaction transaction(session);
        auto book = session.find<Book>().where("title = ?").bind("C++ in 21 Days").limit(1).resultValue();

        if (book) {
            std::cout << "[Updating book: " << book->title << "]" << std::endl;
            book.modify()->title = "C++ in 21 Days (2nd Edition)";
            std::cout << "[OK] New title: " << book->title << std::endl;
        } else {
            std::cout << "[WARN] Book not found for update" << std::endl;
        }

        auto stock = session.find<Stock>().limit(1).resultValue();
        if (stock) {
            std::cout << "[Updating stock: was " << stock->count << " copies]" << std::endl;
            stock.modify()->count = 45;
            std::cout << "[OK] Now " << stock->count << " copies" << std::endl;
        }

        transaction.commit();
    }
}

void demonstrateDeleteOperations(dbo::Session& session)
{
    printHeader("STEP 3: DELETE OPERATIONS (DELETE)");

    {
        dbo::Transaction transaction(session);

        // Delete one sale as an example
        auto sale = session.find<Sale>().limit(1).resultValue();
        if (sale) {
            std::cout << "[Deleting sale ID: " << sale.id() << "]" << std::endl;
            sale.remove();
            std::cout << "[OK] Sale deleted" << std::endl;
        } else {
            std::cout << "[WARN] No sales to delete" << std::endl;
        }

        transaction.commit();
    }
}

int main() {
    std::cout << "\n";
    printHeader("BOOKSTORE MANAGEMENT SYSTEM");
    std::cout << "ORM classes using Wt::Dbo library\n";
    std::cout << "Database schema: publisher -> book -> stock -> sale\n\n";

    DatabaseManager dbManager(
        "localhost",
        "5432",
        "bookstore_db",
        "postgres",
        "your_password_here"
    );

    try
    {

        std::cout << "[CHECK] Verifying PostgreSQL connection..." << std::endl;

        if (!dbManager.ensureDatabaseExists())
        {
            std::cerr << "\n[ERROR] Failed to ensure database existence. Program terminated." << std::endl;
            std::cerr << "\nManual database creation:" << std::endl;
            std::cerr << "  1. Open PostgreSQL command line: psql -U postgres" << std::endl;
            std::cerr << "  2. Execute: CREATE DATABASE bookstore_db;" << std::endl;
            std::cerr << "  3. Run the program again" << std::endl;
            return 1;
        }


        std::cout << "\n[CONNECT] Connecting to database..." << std::endl;
        auto postgres = std::make_unique<dbo::backend::Postgres>(dbManager.getConnectionString(true));

        dbo::Session session;
        session.setConnection(std::move(postgres));

        session.mapClass<Publisher>("publisher");
        session.mapClass<Book>("book");
        session.mapClass<Shop>("shop");
        session.mapClass<Stock>("stock");
        session.mapClass<Sale>("sale");

        std::cout << "[CREATE] Creating tables (if not exist)..." << std::endl;
        {
            dbo::Transaction transaction(session);
            session.createTables();
            std::cout << "[OK] Tables ready" << std::endl;
        }

        populateTestData(session);

        printHeader("STEP 4: READING DATA (READ)");

        showAllPublishers(session);
        showAllBooks(session);
        showAllShops(session);
        showAllStock(session);
        showAllSales(session);

        demonstrateUpdateOperations(session);

        std::cout << "\n[Data after update:]" << std::endl;
        showAllBooks(session);
        showAllStock(session);

        demonstrateDeleteOperations(session);

        std::cout << "\n[Data after deletion:]" << std::endl;
        showAllSales(session);

        demonstrateComplexQueries(session);

        printHeader("FINAL STATISTICS");

        {
            dbo::Transaction transaction(session);

            int publisherCount = session.find<Publisher>().resultList().size();
            int bookCount = session.find<Book>().resultList().size();
            int shopCount = session.find<Shop>().resultList().size();
            int stockCount = session.find<Stock>().resultList().size();
            int saleCount = session.find<Sale>().resultList().size();

            std::cout << "\n  [Publishers]: " << publisherCount << std::endl;
            std::cout << "  [Books]: " << bookCount << std::endl;
            std::cout << "  [Shops]: " << shopCount << std::endl;
            std::cout << "  [Stock records]: " << stockCount << std::endl;
            std::cout << "  [Sales]: " << saleCount << std::endl;

            int totalBooksInStock = 0;
            auto stocks = session.find<Stock>();
            for (const auto& stock : stocks)
            {
                totalBooksInStock += stock->count;
            }
            std::cout << "  [Total books in stock]: " << totalBooksInStock << std::endl;

            double totalRevenue = 0.0;
            auto sales = session.find<Sale>();
            for (const auto& sale : sales)
            {
                totalRevenue += sale->price * sale->count;
            }
            std::cout << "  [Total revenue]: " << std::fixed << std::setprecision(2)
                      << totalRevenue << " RUB" << std::endl;
        }

        printHeader("PROGRAM SUCCESSFULLY COMPLETED");
        std::cout << "\n[SUCCESS] All CRUD operations completed successfully!" << std::endl;
        std::cout << "[INFO] Database is ready for work.\n\n";

    } catch (const std::exception& e)
    {
        std::cerr << "\n[CRITICAL ERROR]: " << e.what() << std::endl;
        std::cerr << "\nPlease check:" << std::endl;
        std::cerr << "  1. Is PostgreSQL server running?" << std::endl;
        std::cerr << "  2. Is the password correct in connection string (line ~420)" << std::endl;
        std::cerr << "  3. Is port 5432 not blocked by firewall?" << std::endl;
        std::cerr << "  4. Is Wt::Dbo library installed with PostgreSQL support?" << std::endl;
        return 1;
    }

    return EXIT_SUCCESS;
}
