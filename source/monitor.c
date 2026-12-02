/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: valmoral <valmoral@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 17:25:49 by valmoral          #+#    #+#             */
/*   Updated: 2026/12/02 16:26:33 by valmoral         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

static void	wake_up_all(t_data *data)
{
	int	i;

	i = 0;
	while (i < data->params.number_of_coders)
	{
		pthread_mutex_lock(&data->dongles[i].mutex);
		pthread_cond_broadcast(&data->dongles[i].cond);
		pthread_mutex_unlock(&data->dongles[i].mutex);
		i++;
	}
}

static void	trigger_burnout(t_data *data, int i)
{
	pthread_mutex_lock(&data->print_mutex);
	pthread_mutex_lock(&data->stop_mutex);
	if (data->stop_flag == 0)
	{
		data->stop_flag = 1;
		printf("%ld %d burned out\n",
			get_time() - data->params.start_time, data->coders[i].id);
	}
	pthread_mutex_unlock(&data->stop_mutex);
	pthread_mutex_unlock(&data->print_mutex);
	wake_up_all(data);
}

void	trigger_completion(t_data *data)
{
	pthread_mutex_lock(&data->stop_mutex);
	data->stop_flag = 1;
	pthread_mutex_unlock(&data->stop_mutex);
	wake_up_all(data);
}

static int	check_coder_status(t_data *data, int i, int *finished)
{
	pthread_mutex_lock(&data->coders[i].coder_mutex);
	if (data->coders[i].compile_counter
		>= data->params.number_of_compiles_required)
		(*finished)++;
	else if (get_time() - data->coders[i].last_compile_start
		>= data->params.time_to_burnout)
	{
		pthread_mutex_unlock(&data->coders[i].coder_mutex);
		trigger_burnout(data, i);
		return (1);
	}
	pthread_mutex_unlock(&data->coders[i].coder_mutex);
	return (0);
}

void	*monitor_routine(void *arg)
{
	t_data	*data;
	int		finished;
	int		i;

	data = (t_data *)arg;
	while (check_stop(&data->coders[0]) == 0)
	{
		finished = 0;
		i = -1;
		while (++i < data->params.number_of_coders)
			if (check_coder_status(data, i, &finished))
				return (NULL);
		if (finished == data->params.number_of_coders)
		{
			trigger_completion(data);
			return (NULL);
		}
		usleep(1000);
	}
	return (NULL);
}
