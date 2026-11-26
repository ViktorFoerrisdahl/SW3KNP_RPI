/*
 * KNP module 2 Sample starter code using Restinio library (HTTP with C++) for Client-Server
 * and you can also use this in your PRJ3 project
 * Underviser: "Jenny" Jung Min Kim
 *
 * Purpose:
 *   Minimal example showing how to use the Restinio library to handle HTTP protocol and
 *   HTTP-based Client–Server communication.
 *   (You’ll learn HTTP and implementations in detail in November in the KNP course.)
 *
 * IMPORTANT — Adapt for your PRJ3 project:
 *   ( You will learn these steps in KNP module 2 gradually)
 *   1) Replace book_t/book_collection/book_collection_t/book_handler_t
 *      with your own data structure, collections, and handlers.
 *   2) Update the initial values in main() to match your data and logic.
 *   3) Add the HTTP endpoints you need (GET/POST/PUT/DELETE, etc.).
 */

#include <iostream>
#include <json_dto/pub.hpp>
#include <optional>
#include <restinio/all.hpp>
#include <restinio/websocket/websocket.hpp>

struct place_t
{
    place_t() = default;

    place_t(std::string placeName, float lat, float longi)
        : placeName_(std::move(placeName)), latitude_(std::move(lat)), longitude_(std::move(longi))
    {
    }

    template <typename JSON_IO> void json_io(JSON_IO &io)
    {
        io &json_dto::mandatory("Placename", placeName_) & json_dto::optional_no_default("Latitude", latitude_) &
            json_dto::optional_no_default("Longitude", longitude_);
    }

    std::string placeName_;
    std::optional<float> latitude_;
    std::optional<float> longitude_;
};

struct weather_data_t
{
    weather_data_t() = default;

    weather_data_t(std::string id, std::string date, std::string time, place_t place, float temp, float humid)
        : id_(std::move(id)), date_(std::move(date)), time_(std::move(time)), place_(std::move(place)),
          temperature_(std::move(temp)), humidity_(std::move(humid))
    {
    }

    template <typename JSON_IO> void json_io(JSON_IO &io)
    {
        io &json_dto::mandatory("id", id_) & json_dto::mandatory("date", date_) & json_dto::mandatory("time", time_) &
            json_dto::mandatory("place", place_) & json_dto::optional_no_default("temperature", temperature_) &
            json_dto::optional_no_default("humidity", humidity_);
    }

    std::string id_;
    std::string date_;
    std::string time_;
    place_t place_;
    std::optional<float> temperature_;
    std::optional<float> humidity_;
};

//=========================*/
// Example data structure
// TODO later: Replace 'book_t' with your own struct (e.g. something_t).
//=========================*/
struct book_t // This is Data structure (sample code has book_t, you need to define your own data struct)
{
    book_t() = default;

    book_t(std::string author, std::string title) : m_author{std::move(author)}, m_title{std::move(title)}
    {
    }

    template <typename JSON_IO> void json_io(JSON_IO &io)
    {
        io &json_dto::mandatory("author", m_author) & json_dto::mandatory("title", m_title);
    }

    std::string m_author;
    std::string m_title;
};

//=========================*/
// Todo later: Change this alias for your project type, e.g. vector<something_t>
//=========================*/
using book_collection_t = std::vector<book_t>;

using weather_collection_t = std::vector<weather_data_t>;

namespace rr = restinio::router;
using router_t = rr::express_router_t<>;

// websocket
namespace rws = restinio::websocket::basic;
using traits_t =
    restinio::traits_t<restinio::asio_timer_manager_t, restinio::single_threaded_ostream_logger_t, router_t>;
using ws_registry_t = std::map<std::uint64_t, rws::ws_handle_t>; // Alias for container with stored websocket handles.

//=========================*/
// HTTP handler class
// TODO later: Rename/modify methods for your data model
//=========================*/
class books_handler_t
{
  public:
    explicit books_handler_t(book_collection_t &books) : m_books(books)
    {
    }

    auto on_books_list(const restinio::request_handle_t &req, rr::route_params_t) const
    {
        auto resp = init_resp(req->create_response());

        resp.set_body("Book collection (book count: " + std::to_string(m_books.size()) + ")\n");

        for (std::size_t i = 0; i < m_books.size(); ++i)
        {
            resp.append_body(std::to_string(i + 1) + ". ");
            const auto &b = m_books[i];
            resp.append_body(b.m_title + " [" + b.m_author + "]\n");
        }

        resp.append_body("\n");

        return resp.done();
    }

  private:
    book_collection_t &m_books; // TODO: Replace 'book_collection_t', m_books with your own ..

    template <typename RESP> static RESP init_resp(RESP resp)
    {
        resp.append_header("Server", "RESTinio sample server /v.0.6")
            .append_header_date_field()
            .append_header("Content-Type", "text/plain; charset=utf-8");
        return resp;
    }

    static void mark_as_bad_request(auto &resp) // (auto & resp) with C++20 , if C++17, it should be (RESP & resp)
    {
        resp.header().status_line(restinio::status_bad_request());
    }
};

class weather_handler_t
{
  public:
    explicit weather_handler_t(weather_collection_t &weather_data) : weather_datas(weather_data)
    {
    }

    auto on_weather_list(const restinio::request_handle_t &req, rr::route_params_t) const
    {
        auto resp = init_resp(req->create_response());

        resp.set_body(json_dto::to_json(weather_datas));

        return resp.done();
    }

    auto on_weather_get_latest(const restinio::request_handle_t &req, rr::route_params_t) const
    {
        auto resp = init_resp(req->create_response());
        std::vector<weather_data_t> temp1 = weather_datas;
        std::vector<weather_data_t> three_biggist;
        try
        {

            for (int j = 0; j < 3; j++)
            {
                auto biggest = temp1[0].date_;
                int biggest_index = 0;
                for (int i = 1; i < temp1.size(); i++)

                {
                    if (biggest < temp1[i].date_)
                    {
                        biggest = temp1[i].date_;
                        biggest_index = i;
                    }
                }
                three_biggist.emplace_back(temp1[biggest_index]);
                temp1[biggest_index].date_ = "0";
            }
        }
        catch (const std::exception &e)
        {
            mark_as_bad_request(resp);
        }

        resp.set_body(json_dto::to_json(three_biggist));

        return resp.done();
    }

    auto on_new_weather_entry(const restinio::request_handle_t &req, rr::route_params_t)
    {
        auto resp = init_resp(req->create_response());

        // laver vores input om til json format:
        auto input_json = json_dto::from_json<weather_data_t>(req->body());

        try
        {
            for (auto i : weather_datas)
            {
                if (i.id_ == input_json.id_)
                {
                    mark_as_bad_request(resp);
                    return resp.done();
                }
            }
        }
        catch (const std::exception &e)
        {
            mark_as_bad_request(resp);
            return resp.done();
        }

        int amount_of_entry_with_same_date{0};

        try
        {
            for (auto i : weather_datas)
            {
                if (i.date_ == input_json.date_)
                {
                    amount_of_entry_with_same_date++;
                }
            }
            if (amount_of_entry_with_same_date < 3)
            {
                weather_datas.emplace_back(json_dto::from_json<weather_data_t>(req->body()));
            }
            else
            {
                mark_as_bad_request(resp);
            }
        }
        catch (const std::exception &e)
        {
            mark_as_bad_request(resp);
        }

		sendMessage("POST Happend on ID:" + input_json.id_);


        return resp.done();
    }

    auto on_weather_get_date(const restinio::request_handle_t &req, rr::route_params_t params)
    {
        auto resp = init_resp(req->create_response());

        std::vector<weather_data_t> target;

        auto date = restinio::utils::unescape_percent_encoding(params["date"]);
        try
        {
            for (auto i : weather_datas)
            {
                if (date == i.date_)
                {
                    target.emplace_back(i);
                }
            }
        }
        catch (const std::exception &e)
        {
            mark_as_bad_request(resp);
        }

        resp.set_body(json_dto::to_json(target));

        return resp.done();
    }

    auto on_weather_get_id(const restinio::request_handle_t &req, rr::route_params_t params)
    {
        auto resp = init_resp(req->create_response());

        std::vector<weather_data_t> target;

        auto id_ = restinio::utils::unescape_percent_encoding(params["id"]);
        try
        {
            for (auto i : weather_datas)
            {
                if (id_ == i.id_)
                {
                    target.emplace_back(i);
                }
            }
        }
        catch (const std::exception &e)
        {
            mark_as_bad_request(resp);
        }

        if (target.empty())
        {
            mark_as_bad_request(resp);
            return resp.done();
        }

        resp.set_body(json_dto::to_json(target));

        return resp.done();
    }

    auto on_weather_edit_data_by_id(const restinio::request_handle_t &req, rr::route_params_t params)
    {
        auto resp = init_resp(req->create_response());

        // laver vores input om til json format:
        auto input_json = json_dto::from_json<weather_data_t>(req->body());

        int index_to_be_replaced{-1};

        auto id_ = restinio::utils::unescape_percent_encoding(params["id"]);
        try
        {
            for (auto i = 0; i < weather_datas.size(); i++)
            {
                if (id_ == weather_datas[i].id_)
                {
                    index_to_be_replaced = i;
                }
            }
        }
        catch (const std::exception &e)
        {
            mark_as_bad_request(resp);
            return resp.done();
        }

        if (index_to_be_replaced == -1)
        {
            mark_as_bad_request(resp);
            return resp.done();
        }

        if (input_json.date_ == "" || input_json.date_ == weather_datas[index_to_be_replaced].date_)
        {
            // gør ingenting
        }
        else
        {
            weather_datas[index_to_be_replaced].date_ = input_json.date_;
        }

        if (input_json.time_ == "" || input_json.time_ == weather_datas[index_to_be_replaced].time_)
        {
            // gør ingenting
        }
        else
        {
            weather_datas[index_to_be_replaced].time_ = input_json.time_;
        }

        if (input_json.place_.placeName_ == "" ||
            input_json.place_.placeName_ == weather_datas[index_to_be_replaced].place_.placeName_)
        {
            // gør ingenting
        }
        else
        {
            weather_datas[index_to_be_replaced].place_.placeName_ = input_json.place_.placeName_;
        }

        if (!input_json.humidity_.has_value() || input_json.humidity_ == weather_datas[index_to_be_replaced].humidity_)
        {
            // Gør ingenting
        }
        else
        {
            weather_datas[index_to_be_replaced].humidity_ = input_json.humidity_;
        }

        if (!input_json.temperature_.has_value() ||
            input_json.temperature_ == weather_datas[index_to_be_replaced].temperature_)
        {
            // Gør ingenting
        }
        else
        {
            weather_datas[index_to_be_replaced].temperature_ = input_json.temperature_;
        }

        if (!input_json.place_.latitude_.has_value() ||
            input_json.place_.latitude_ == weather_datas[index_to_be_replaced].place_.latitude_)
        {
            // Gør ingenting
        }
        else
        {
            weather_datas[index_to_be_replaced].place_.latitude_ = input_json.place_.latitude_;
        }

        if (!input_json.place_.longitude_.has_value() ||
            input_json.place_.longitude_ == weather_datas[index_to_be_replaced].place_.longitude_)
        {
            // Gør ingenting
        }
        else
        {
            weather_datas[index_to_be_replaced].place_.longitude_ = input_json.place_.longitude_;
        }

		if (index_to_be_replaced != -1)
		{
			sendMessage("PUT Happend on ID:" + id_);
			std::cout << "message has been sent to socket from put / edit \n";
		}

        return resp.done();
    }

    auto on_weather_Delete_data_by_id(const restinio::request_handle_t &req, rr::route_params_t params)
    {
        auto resp = init_resp(req->create_response());

        bool Deleted = false;

        auto id_ = restinio::utils::unescape_percent_encoding(params["id"]);
        try
        {
            for (auto it = weather_datas.begin(); it != weather_datas.end();)
            {
                if (it->id_ == id_)
                {
                    it = weather_datas.erase(it);
                    Deleted = true;
					sendMessage("Delete Happend on ID:" + id_);
                    break;
                }
                else
                {
                    ++it;
                }
            }
        }
        catch (const std::exception &e)
        {
            mark_as_bad_request(resp);
            return resp.done();
        }

        if (!Deleted)
        {
            mark_as_bad_request(resp);
            return resp.done();
        }

        return resp.done();
    }

    auto on_live_update(const restinio::request_handle_t &req, rr::route_params_t params)
    {
        if (restinio::http_connection_header_t::upgrade == req->header().connection())
        {
            auto wsh = rws::upgrade<traits_t>(*req, rws::activation_t::immediate, [this](auto wsh, auto m)
			{
				if (rws::opcode_t::text_frame == m->opcode() ||
					rws::opcode_t::binary_frame == m->opcode() ||
					rws::opcode_t::continuation_frame == m->opcode())
				{
					wsh->send_message(*m);
				}
				else if (rws::opcode_t::ping_frame == m->opcode())
				{
					auto resp = *m;
					resp.set_opcode(rws::opcode_t::pong_frame);
					wsh->send_message(resp);
				}
				else if (rws::opcode_t::connection_close_frame == m->opcode())
				{
					m_registry.erase(wsh->connection_id());
				}
			});

            m_registry.emplace(wsh->connection_id(), wsh);

            return restinio::request_accepted();
        }

        return restinio::request_rejected();
    }

    auto options(const restinio::request_handle_t &req, rr::route_params_t) const
    {
        auto resp = req->create_response();

        resp.append_header(restinio::http_field::access_control_allow_origin, "*")
            .append_header(restinio::http_field::access_control_allow_methods, "GET, POST, PUT, DELETE, OPTIONS")
            .append_header(restinio::http_field::access_control_allow_headers, "Content-Type")
            .append_header(restinio::http_field::access_control_max_age, "86400");

        return resp.done();
    }

  private:

	ws_registry_t m_registry;
	
    void sendMessage(std::string message)
    {
        for (auto [k, v] : m_registry)
        {
            v->send_message(rws::final_frame, rws::opcode_t::text_frame, message);
        }
    }
    weather_collection_t &weather_datas; // TODO: Replace 'book_collection_t', m_books with your own ..

    template <typename RESP> static RESP init_resp(RESP resp)
    {
        resp.append_header("Server", "RESTinio sample server /v.0.6")
            .append_header_date_field()
            .append_header("Content-Type", "application/json")
            .append_header(restinio::http_field::access_control_allow_origin, "*");
        return resp;
    }

    static void mark_as_bad_request(auto &resp) // (auto & resp) with C++20 , if C++17, it should be (RESP & resp)
    {
        resp.header().status_line(restinio::status_bad_request());
    }
};

//=========================*/
// Router setup
// TODO later: Add new endpoints for your project (HTTP POST, PUT, etc.) - we will learn gradually in lecture KNP
// module2
//=========================*/
auto server_handler(book_collection_t &book_collection, weather_collection_t &weather_collection) // replace book_ ..
{
    auto router = std::make_unique<router_t>();
    auto Book_handler = std::make_shared<books_handler_t>(std::ref(book_collection));
    auto weather_handler = std::make_shared<weather_handler_t>(std::ref(weather_collection));

    auto book_by = [&](auto method)
    {
        using namespace std::placeholders;
        return std::bind(method, Book_handler, _1, _2);
    };

    auto weather_by = [&](auto method)
    {
        using namespace std::placeholders;
        return std::bind(method, weather_handler, _1, _2);
    };

    // Example: GET /
    router->http_get("/books", book_by(&books_handler_t::on_books_list)); // replace book_ ..

    router->add_handler(restinio::http_method_options(), "/weather/websocket", weather_by(&weather_handler_t::options));
    router->http_get("/weather/websocket", weather_by(&weather_handler_t::on_live_update)); 

    router->add_handler(restinio::http_method_options(), "/weather", weather_by(&weather_handler_t::options));
    router->http_get("/weather", weather_by(&weather_handler_t::on_weather_list)); // replace book_ ..

    router->add_handler(restinio::http_method_options(), "/weather/latest", weather_by(&weather_handler_t::options));
    router->http_get("/weather/latest", weather_by(&weather_handler_t::on_weather_get_latest));

    router->add_handler(restinio::http_method_options(), "/weather/id/:id", weather_by(&weather_handler_t::options));
    router->http_get("/weather/id/:id", weather_by(&weather_handler_t::on_weather_get_id));

    router->add_handler(restinio::http_method_options(), "/weather/date/:date",
                        weather_by(&weather_handler_t::options));
    router->http_get("/weather/date/:date", weather_by(&weather_handler_t::on_weather_get_date));

    // Post
    router->add_handler(restinio::http_method_options(), "/weather/insert", weather_by(&weather_handler_t::options));
    router->http_post("/weather/insert", weather_by(&weather_handler_t::on_new_weather_entry));

    router->add_handler(restinio::http_method_options(), "/weather/edit/:id", weather_by(&weather_handler_t::options));
    router->http_put("/weather/edit/:id", weather_by(&weather_handler_t::on_weather_edit_data_by_id));

    // Delete
    router->add_handler(restinio::http_method_options(), "/weather/delete/:id",
                        weather_by(&weather_handler_t::options));
    router->http_delete("/weather/delete/:id", weather_by(&weather_handler_t::on_weather_Delete_data_by_id));

    return router;
}

//=========================*/
// Main entry point
//=========================*/
int main()
{
    using namespace std::chrono;

    try
    {
        using traits_t =
            restinio::traits_t<restinio::asio_timer_manager_t, restinio::single_threaded_ostream_logger_t, router_t>;

        //=========================*/
        // TODO later: Replace this hardcoded collection with your own initial values
        //=========================*/
        book_collection_t book_collection{{"Agatha Christie", "Murder on the Orient Express"},
                                          {"Agatha Christie", "Sleeping Murder"},
                                          {"B. Stroustrup", "The C++ Programming Language"}};

        place_t skjern("Skjern", 55.94, 8.49);

        weather_collection_t skjern_data{
            {"1", "20261211", "12:00", skjern, 2.2, 23},  {"2", "20261213", "15:00", skjern, 1.2, 24},
            {"3", "20231123", "15:00", skjern, 5.2, 98},  {"4", "20291123", "15:00", skjern, 1.2, 43},
            {"5", "20221123", "15:00", skjern, 32.2, 76}, {"6", "20231123", "15:00", skjern, 12.2, 45}};
        //=========================*/
        // Run server
        // IMPORTANT:
        //   - "0.0.0.0" means server listens on ALL network interfaces.
        //   - Use Pi's IP + port 8080 to connect from another device.
        //=========================*/
        restinio::run(restinio::on_this_thread<traits_t>()
                          .address("0.0.0.0") // For Pi: allow access from outside
                          .port(8080)         // Default port, change if needed
                          .request_handler(server_handler(book_collection, skjern_data))
                          .read_next_http_message_timelimit(10s)
                          .write_http_response_timelimit(1s)
                          .handle_request_timeout(1s));
    }
    catch (const std::exception &ex)
    {
        std::cerr << "Error: " << ex.what() << std::endl;
        return 1;
    }

    return 0;
}
